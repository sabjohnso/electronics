// The live orders of the book: a hash table of 2^SLOT_BITS slots with
// linear probing, from the 64-bit order reference (<key>) to the side, the
// ladder index and the shares of the order.  The table is in a memory of
// 32-bit words outside the module, four words for each slot:
//
//   4 * slot + 0  {valid, sell, 17'b0, index[12:0]}
//   4 * slot + 1  key[63:32]
//   4 * slot + 2  key[31:0]
//   4 * slot + 3  shares
//
// The memory gives the word at <address> one clock cycle later on
// <read_data>.  The home slot of a key is the exclusive or of its SLOT_BITS
// chunks.  A probe starts at the home slot and goes to the next slot until
// it finds the key or an empty slot.  The probe reads one word in each
// clock cycle; an empty slot ends it at its first word, and a different
// upper half of the key sends it to the next slot at the second.  When a
// FIND ends at an empty slot, the module keeps that slot: an INSERT of the
// same key, with no INSERT, UPDATE or REMOVE between, writes there without
// a probe.
//
// A <start> pulse runs the operation <op> on <key>; <done> is high for one
// clock cycle at the end:
//
//   0 FIND    <found>, and the <sell>, <index> and <shares> of the key
//   1 INSERT  a key that is not in the table, with <sell_in>, <index_in>
//             and <shares_in>; the table must keep one slot empty
//   2 UPDATE  the shares of the key become <shares_in>
//   3 REMOVE  the key leaves the table; then the entries after it move
//             back while their home slot allows it (backward-shift
//             deletion), so the table needs no tombstones
module order_table #(
    parameter integer SLOT_BITS = 12,
    parameter integer ADDRESS_BITS = SLOT_BITS + 2
) (
    input  wire                    clk,
    input  wire                    start,
    input  wire [1:0]              op,
    input  wire [63:0]             key,
    input  wire                    sell_in,
    input  wire [12:0]             index_in,
    input  wire [31:0]             shares_in,
    output reg                     done = 1'b0,
    output reg                     found = 1'b0,
    output reg                     sell = 1'b0,
    output reg  [12:0]             index = 13'd0,
    output reg  [31:0]             shares = 32'd0,
    output reg  [ADDRESS_BITS-1:0] address = 0,
    output reg                     write_enable = 1'b0,
    output reg  [31:0]             write_data = 32'd0,
    input  wire [31:0]             read_data
);
  localparam [1:0] FIND = 2'd0, INSERT = 2'd1, UPDATE = 2'd2, REMOVE = 2'd3;
  localparam [1:0] META = 2'd0, KEY_HIGH = 2'd1, KEY_LOW = 2'd2, SHARES = 2'd3;

  localparam [3:0] IDLE = 4'd0, READ_META = 4'd1, READ_HIGH = 4'd2,
                   READ_LOW = 4'd3, READ_SHARES = 4'd4, DECIDE = 4'd5,
                   WRITE_ENTRY = 4'd6, CLEAR = 4'd7, ADVANCE = 4'd8,
                   FINISH = 4'd9;

  reg [3:0]           state = IDLE;
  reg [1:0]           operation = FIND;
  reg [63:0]          wanted = 64'd0;     // the key of the operation
  reg [SLOT_BITS-1:0] slot = 0;           // the slot of the probe
  reg [SLOT_BITS-1:0] hole = 0;           // REMOVE: the empty slot
  reg                 shifting = 1'b0;    // REMOVE: after the key left
  reg [31:0]          meta = 32'd0;       // the words of <slot>
  reg [31:0]          key_high = 32'd0;
  reg [31:0]          key_low = 32'd0;
  reg [31:0]          entry_shares = 32'd0;
  reg [1:0]           word = 2'd0;        // WRITE_ENTRY: the next word
  reg [SLOT_BITS-1:0] target = 0;         // WRITE_ENTRY: the slot

  // The empty slot where the last FIND ended, for an INSERT of its key.
  reg                 free_valid = 1'b0;
  reg [63:0]          free_key = 64'd0;
  reg [SLOT_BITS-1:0] free_slot = 0;

  wire [63:0] slot_key = {key_high, key_low};

  always @(posedge clk) begin
    done         <= 1'b0;
    write_enable <= 1'b0;
    case (state)
      IDLE: begin
        if (start) begin
          operation <= op;
          wanted    <= key;
          slot      <= home(key);
          shifting  <= 1'b0;
          address   <= word_address(home(key), META);
          state     <= READ_META;
          if (op != FIND) free_valid <= 1'b0;
          if (op == INSERT && free_valid && key == free_key) begin
            found <= 1'b0;
            new_entry(free_slot, key);
          end
        end
      end
      // The read pipeline: each state gives the next address and takes the
      // word of the address two states before.
      READ_META: begin
        address <= word_address(slot, KEY_HIGH);
        state   <= READ_HIGH;
      end
      READ_HIGH: begin
        meta    <= read_data;
        address <= word_address(slot, KEY_LOW);
        state   <= READ_LOW;
        if (!read_data[31]) begin  // an empty slot
          if (shifting) state <= FINISH;
          else empty_slot();
        end
      end
      READ_LOW: begin
        key_high <= read_data;
        address  <= word_address(slot, SHARES);
        state    <= READ_SHARES;
        if (!shifting && read_data != wanted[63:32]) next_slot();
      end
      READ_SHARES: begin
        key_low <= read_data;
        state   <= DECIDE;
      end
      DECIDE: begin
        entry_shares <= read_data;
        if (shifting) shift();
        else probe();
      end
      WRITE_ENTRY: write_word();
      CLEAR: begin
        // The removed key, or the entry that moved, leaves its slot.
        write_enable <= 1'b1;
        address      <= word_address(slot, META);
        write_data   <= 32'd0;
        if (operation == REMOVE) begin
          shifting <= 1'b1;
          hole     <= slot;
          state    <= ADVANCE;
        end else begin
          state <= FINISH;
        end
      end
      // After the write of CLEAR, which needs <address> in its cycle.
      ADVANCE: next_slot();
      default: begin  // FINISH
        done  <= 1'b1;
        state <= IDLE;
      end
    endcase
  end

  // The probe for <wanted> at <slot>; <entry_shares> comes in this cycle
  // on <read_data>.
  task probe;
    begin
      if (slot_key == wanted) begin
        found  <= 1'b1;
        sell   <= meta[30];
        index  <= meta[12:0];
        shares <= read_data;
        case (operation)
          UPDATE: begin
            write_enable <= 1'b1;
            address      <= word_address(slot, SHARES);
            write_data   <= shares_in;
            state        <= FINISH;
          end
          REMOVE:  state <= CLEAR;
          default: state <= FINISH;
        endcase
      end else begin
        next_slot();
      end
    end
  endtask

  // The probe for <wanted> reached the empty slot <slot>.
  task empty_slot;
    begin
      found <= 1'b0;
      if (operation == INSERT) begin
        new_entry(slot, wanted);
      end else begin
        if (operation == FIND) begin
          free_valid <= 1'b1;
          free_key   <= wanted;
          free_slot  <= slot;
        end
        state <= FINISH;
      end
    end
  endtask

  // An INSERT of <new_key> writes its entry to the empty slot <at>.
  task new_entry(input [SLOT_BITS-1:0] at, input [63:0] new_key);
    begin
      target       <= at;
      meta         <= {1'b1, sell_in, 17'd0, index_in};
      key_high     <= new_key[63:32];
      key_low      <= new_key[31:0];
      entry_shares <= shares_in;
      word         <= META;
      state        <= WRITE_ENTRY;
    end
  endtask

  // REMOVE after the key left: the entry at <slot> (not empty, see
  // READ_HIGH) moves to <hole> if its home slot is not between <hole> and
  // <slot>.
  task shift;
    reg [SLOT_BITS-1:0] from_home;
    reg [SLOT_BITS-1:0] from_hole;
    begin
      from_home = slot - home(slot_key);
      from_hole = slot - hole;
      if (from_home >= from_hole) begin
        target       <= hole;
        entry_shares <= read_data;
        word         <= META;
        state        <= WRITE_ENTRY;
      end else begin
        next_slot();
      end
    end
  endtask

  // Writes the four words of the entry to <target>, then clears <slot> for
  // a move, or ends an insert.
  task write_word;
    begin
      write_enable <= 1'b1;
      address      <= word_address(target, word);
      case (word)
        META:     write_data <= meta;
        KEY_HIGH: write_data <= key_high;
        KEY_LOW:  write_data <= key_low;
        default:  write_data <= entry_shares;
      endcase
      word <= word + 2'd1;
      if (word == SHARES) state <= operation == REMOVE ? CLEAR : FINISH;
    end
  endtask

  task next_slot;
    begin
      slot    <= slot + 1'b1;
      address <= word_address(slot + 1'b1, META);
      state   <= READ_META;
    end
  endtask

  function automatic [SLOT_BITS-1:0] home(input [63:0] value);
    integer i;
    reg [63:0] chunk;
    begin
      home = 0;
      for (i = 0; i < 64; i = i + SLOT_BITS) begin
        chunk = value >> i;
        home  = home ^ chunk[SLOT_BITS-1:0];
      end
    end
  endfunction

  function automatic [ADDRESS_BITS-1:0] word_address(
      input [SLOT_BITS-1:0] s, input [1:0] w);
    word_address = {s, w};
  endfunction
endmodule
