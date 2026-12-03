// One bit for each level of the two ladders of price_ladder: the bit of a
// level is set while the level has shares.  The search for the next level
// below (bids) or above (asks) an index reads at most three words, so it
// takes a few clock cycles, whatever the distance.
//
// The bits are in three layers, for each side:
//   leaf words   16 bits, one bit for each level            (EBR)
//   middle words 16 bits, one bit for each leaf word        (EBR)
//   top          32 bits, one bit for each middle word      (registers)
// A bit of a higher layer is set while its word below is not zero.  The
// top has room for 32 middle words, so LADDER_BITS is at most 13; it is at
// least 4.
//
// A <start> pulse takes <op>, <side> and <index>; <done> is high for one
// clock cycle at the end:
//   SET    the bit of the level <index>
//   CLEAR  the bit of the level <index>
//   BELOW  the CLEAR of <index>, and <found> and <found_index>: the
//          highest set level below <index>
//   ABOVE  the CLEAR of <index>, and the lowest set level above <index>
// A search clears the level of its index in the same pass over the words,
// because price_ladder searches only when that level becomes empty.
// A <clear_all> pulse while <idle> is high clears all the bits, one word in
// each clock cycle; the module does the same after power-on.
module level_bitmap #(
    parameter integer LADDER_BITS = 13
) (
    input  wire                   clk,
    input  wire                   start,
    input  wire [1:0]             op,
    input  wire                   side,
    input  wire [LADDER_BITS-1:0] index,
    input  wire                   clear_all,
    output wire                   idle,
    output reg                    done = 1'b0,
    output reg                    found = 1'b0,
    output reg  [LADDER_BITS-1:0] found_index = 0
);
  localparam [1:0] SET = 2'd0, CLEAR = 2'd1, BELOW = 2'd2;

  localparam integer LEAF_WORDS = (1 << LADDER_BITS) / 16;  // on each side
  localparam integer MIDDLE_WORDS = LEAF_WORDS > 16 ? LEAF_WORDS / 16 : 1;
  localparam integer LEAF_ADDRESS_BITS = $clog2(2 * LEAF_WORDS);
  localparam integer MIDDLE_ADDRESS_BITS = $clog2(2 * MIDDLE_WORDS);
  localparam [31:0] LEAF_WORDS_VALUE = LEAF_WORDS;
  localparam [31:0] MIDDLE_WORDS_VALUE = MIDDLE_WORDS;
  localparam integer CLEAR_BITS = LEAF_ADDRESS_BITS + 1;
  localparam integer LAST_CLEAR_WORD = 2 * LEAF_WORDS - 1;
  localparam [CLEAR_BITS-1:0] LAST_CLEAR = LAST_CLEAR_WORD[CLEAR_BITS-1:0];

  localparam [3:0] CLEARING = 4'd0, IDLE = 4'd1, LEAF_READ = 4'd2,
                   LEAF_CHECK = 4'd3, MIDDLE_READ = 4'd4,
                   MIDDLE_CHECK = 4'd5, UPPER_READ = 4'd6,
                   UPPER_CHECK = 4'd7, LAST_READ = 4'd8, LAST_CHECK = 4'd9;

  reg [3:0]  state = CLEARING;
  reg [1:0]  operation = SET;
  reg        ask = 1'b0;          // the side: 0 bids, 1 asks
  reg [31:0] target = 32'd0;      // the level of the operation
  reg [31:0] word = 32'd0;        // the leaf word of the found level
  reg        leaf_emptied = 1'b0; // the clear left the leaf word at 0
  reg [CLEAR_BITS-1:0] clear_count = 0;
  reg [31:0] top_bids = 32'd0;
  reg [31:0] top_asks = 32'd0;

  // The leaf words of both sides: the bids first, then the asks.
  reg [15:0]                  leaves [0:2*LEAF_WORDS-1];
  reg [LEAF_ADDRESS_BITS-1:0] leaf_address = 0;
  reg [15:0]                  leaf_data = 16'd0;
  reg                         leaf_write = 1'b0;
  reg [LEAF_ADDRESS_BITS-1:0] leaf_write_address = 0;
  reg [15:0]                  leaf_write_data = 16'd0;

  // The middle words of both sides: the bids first, then the asks.
  reg [15:0]                    middles [0:2*MIDDLE_WORDS-1];
  reg [MIDDLE_ADDRESS_BITS-1:0] middle_address = 0;
  reg [15:0]                    middle_data = 16'd0;
  reg                           middle_write = 1'b0;
  reg [MIDDLE_ADDRESS_BITS-1:0] middle_write_address = 0;
  reg [15:0]                    middle_write_data = 16'd0;

  always @(posedge clk) begin
    if (leaf_write) leaves[leaf_write_address] <= leaf_write_data;
    leaf_data <= leaves[leaf_address];
  end

  always @(posedge clk) begin
    if (middle_write) middles[middle_write_address] <= middle_write_data;
    middle_data <= middles[middle_address];
  end

  wire        below = operation == BELOW;
  wire [31:0] leaf_word = target >> 4;   // the leaf word of the target
  wire [31:0] middle_word = target >> 8; // its middle word
  wire [3:0]  leaf_bit = target[3:0];
  wire [3:0]  middle_bit = leaf_word[3:0];
  wire [31:0] top = ask ? top_asks : top_bids;
  wire [15:0] cleared_leaf = leaf_data & ~(16'd1 << leaf_bit);
  wire [15:0] cleared_middle = middle_data & ~(16'd1 << middle_bit);
  wire [15:0] leaf_hits = leaf_data & beyond16(leaf_bit);
  wire [15:0] middle_hits = middle_data & beyond16(middle_bit);
  wire [31:0] top_hits = top & beyond32(middle_word[4:0]);

  // The search of the top, in two register stages: the masked bits, then
  // the nearest bit.  <top>, <target> and <operation> hold from the start
  // of a search, and MIDDLE_CHECK comes three clock cycles later.
  reg [31:0] top_hits_held = 32'd0;
  reg        top_found = 1'b0;
  reg [4:0]  top_pick = 5'd0;

  always @(posedge clk) begin
    top_hits_held <= top_hits;
    top_found     <= top_hits_held != 32'd0;
    top_pick      <= pick32(top_hits_held);
  end

  assign idle = state == IDLE;

  always @(posedge clk) begin
    done         <= 1'b0;
    leaf_write   <= 1'b0;
    middle_write <= 1'b0;
    case (state)
      CLEARING: begin
        write_leaf(clear_count[LEAF_ADDRESS_BITS-1:0], 16'd0);
        middle_write         <= {{(32 - CLEAR_BITS){1'b0}}, clear_count} < 2 * MIDDLE_WORDS_VALUE;
        middle_write_address <= clear_count[MIDDLE_ADDRESS_BITS-1:0];
        middle_write_data    <= 16'd0;
        top_bids          <= 32'd0;
        top_asks          <= 32'd0;
        clear_count       <= clear_count + 1'b1;
        if (clear_count == LAST_CLEAR) state <= IDLE;
      end
      IDLE: begin
        if (clear_all) begin
          clear_count <= 0;
          state       <= CLEARING;
        end else if (start) begin
          operation    <= op;
          ask          <= side;
          target       <= {{(32 - LADDER_BITS){1'b0}}, index};
          leaf_address <= leaf_at(side, {{(32 - LADDER_BITS){1'b0}}, index} >> 4);
          state        <= LEAF_READ;
        end
      end
      LEAF_READ: state <= LEAF_CHECK;
      LEAF_CHECK: begin
        case (operation)
          SET: begin
            write_leaf(leaf_address, leaf_data | (16'd1 << leaf_bit));
            if (leaf_data == 16'd0) begin
              set_top(1'b1);
              read_middle(middle_word);
            end else begin
              finish(1'b0, 32'd0);
            end
          end
          CLEAR: begin
            write_leaf(leaf_address, cleared_leaf);
            if (cleared_leaf == 16'd0) read_middle(middle_word);
            else finish(1'b0, 32'd0);
          end
          default: begin  // BELOW, ABOVE
            write_leaf(leaf_address, cleared_leaf);
            leaf_emptied    <= cleared_leaf == 16'd0;
            if (leaf_hits != 16'd0) finish(1'b1, {leaf_word[27:0], pick16(leaf_hits)});
            else read_middle(middle_word);
          end
        endcase
      end
      MIDDLE_READ: state <= MIDDLE_CHECK;
      MIDDLE_CHECK: begin
        case (operation)
          SET: begin
            write_middle(middle_data | (16'd1 << middle_bit));
            finish(1'b0, 32'd0);
          end
          CLEAR: begin
            write_middle(cleared_middle);
            if (cleared_middle == 16'd0) set_top(1'b0);
            finish(1'b0, 32'd0);
          end
          default: begin
            if (leaf_emptied) begin
              write_middle(cleared_middle);
              if (cleared_middle == 16'd0) set_top(1'b0);
            end
            if (middle_hits != 16'd0) begin
              read_last({middle_word[27:0], pick16(middle_hits)});
            end else if (top_found) begin
              word           <= {27'd0, top_pick};
              middle_address <= middle_at(ask, {27'd0, top_pick});
              state          <= UPPER_READ;
            end else begin
              finish(1'b0, 32'd0);
            end
          end
        endcase
      end
      UPPER_READ: state <= UPPER_CHECK;
      // <word> holds the middle word; its nearest set bit is the leaf word.
      UPPER_CHECK: read_last({word[27:0], pick16(middle_data)});
      LAST_READ: state <= LAST_CHECK;
      default: finish(1'b1, {word[27:0], pick16(leaf_data)});  // LAST_CHECK
    endcase
  end

  task write_leaf(input [LEAF_ADDRESS_BITS-1:0] at, input [15:0] value);
    begin
      leaf_write         <= 1'b1;
      leaf_write_address <= at;
      leaf_write_data    <= value;
    end
  endtask

  // The middle word of the last read takes <value>.
  task write_middle(input [15:0] value);
    begin
      middle_write         <= 1'b1;
      middle_write_address <= middle_address;
      middle_write_data    <= value;
    end
  endtask

  task read_middle(input [31:0] middle);
    begin
      middle_address <= middle_at(ask, middle);
      state          <= MIDDLE_READ;
    end
  endtask

  task read_last(input [31:0] leaf);
    begin
      word         <= leaf;
      leaf_address <= leaf_at(ask, leaf);
      state        <= LAST_READ;
    end
  endtask

  task set_top(input value);
    reg [31:0] bit_of;
    begin
      bit_of = 32'd1 << middle_word[4:0];
      if (ask) top_asks <= value ? top_asks | bit_of : top_asks & ~bit_of;
      else top_bids <= value ? top_bids | bit_of : top_bids & ~bit_of;
    end
  endtask

  task finish(input is_found, input [31:0] level);
    begin
      done        <= 1'b1;
      found       <= is_found;
      found_index <= level[LADDER_BITS-1:0];
      state       <= IDLE;
    end
  endtask

  function automatic [LEAF_ADDRESS_BITS-1:0] leaf_at(input s, input [31:0] leaf);
    reg [31:0] wide;
    begin
      wide    = (s ? LEAF_WORDS_VALUE : 32'd0) | (leaf & (LEAF_WORDS_VALUE - 32'd1));
      leaf_at = wide[LEAF_ADDRESS_BITS-1:0];
    end
  endfunction

  function automatic [MIDDLE_ADDRESS_BITS-1:0] middle_at(input s, input [31:0] middle);
    reg [31:0] wide;
    begin
      wide      = (s ? MIDDLE_WORDS_VALUE : 32'd0) | (middle & (MIDDLE_WORDS_VALUE - 32'd1));
      middle_at = wide[MIDDLE_ADDRESS_BITS-1:0];
    end
  endfunction

  // The bits below <at> for a search below, or above <at> for a search
  // above: one comparison for each bit, with no carry chain.
  function automatic [15:0] beyond16(input [3:0] at);
    integer i;
    begin
      for (i = 0; i < 16; i = i + 1)
        beyond16[i] = below ? i[3:0] < at : i[3:0] > at;
    end
  endfunction

  function automatic [31:0] beyond32(input [4:0] at);
    integer i;
    begin
      for (i = 0; i < 32; i = i + 1)
        beyond32[i] = below ? i[4:0] < at : i[4:0] > at;
    end
  endfunction

  // The nearest set bit of bits that are not all 0: the highest for a
  // search below, the lowest for a search above.  Each step takes the half
  // that holds it, so the logic has about 5 levels, not 32.
  function automatic [3:0] pick16(input [15:0] bits);
    reg [7:0] half;
    reg [3:0] quarter;
    reg [1:0] eighth;
    begin
      pick16[3] = below ? |bits[15:8] : ~|bits[7:0];
      half      = pick16[3] ? bits[15:8] : bits[7:0];
      pick16[2] = below ? |half[7:4] : ~|half[3:0];
      quarter   = pick16[2] ? half[7:4] : half[3:0];
      pick16[1] = below ? |quarter[3:2] : ~|quarter[1:0];
      eighth    = pick16[1] ? quarter[3:2] : quarter[1:0];
      pick16[0] = below ? eighth[1] : ~eighth[0];
    end
  endfunction

  function automatic [4:0] pick32(input [31:0] bits);
    reg [15:0] half;
    begin
      pick32[4]   = below ? |bits[31:16] : ~|bits[15:0];
      half        = pick32[4] ? bits[31:16] : bits[15:0];
      pick32[3:0] = pick16(half);
    end
  endfunction
endmodule
