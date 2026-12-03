// The price levels of the book: for each side, a ladder of 2^LADDER_BITS
// levels with the total shares at each price, and the best level of each
// side.  The ladders are in a memory of 32-bit words outside the module, at
// the address {sell, index}.  The memory gives the word at <address> one
// clock cycle later on <read_data>.
//
// A <start> pulse adds <shares> to the level <level_index> of the side
// <sell>, or takes them from it if <subtract> is high (at most the shares
// of the level).  <done> is high for one clock cycle at the end.  A <clear>
// pulse, while <idle> is high, makes both sides empty; the memory outside
// must then hold zeros.  <idle> is high when the module can take a clear,
// and after the clear ends.
//
// The best bid is the highest index with shares, the best ask the lowest.
// <bid_valid> and <ask_valid> are low for an empty side.  level_bitmap
// keeps one bit for each level with shares.  When the best level becomes
// empty, the bitmap gives the next level below (bids) or above (asks) in a
// few clock cycles, and clears the bit of the empty level in the same
// pass.  During the search, the module reads the size of the adjacent level
// (one below for bids, one above for asks).  If that level has shares, it is
// the next best level: the operation ends, and the bitmap ends its clear
// alone.  At the end of a ladder, the adjacent level is the other end of the
// same side, beyond the best level, so its size is 0.  The set or the clear of a bit for another level runs in the
// bitmap after <done>; the next operation waits for it.
module price_ladder #(
    parameter integer LADDER_BITS = 13,
    parameter integer ADDRESS_BITS = LADDER_BITS + 1
) (
    input  wire                    clk,
    input  wire                    start,
    input  wire                    clear,
    input  wire                    subtract,
    input  wire                    sell,
    input  wire [LADDER_BITS-1:0]  level_index,
    input  wire [31:0]             shares,
    output reg                     done = 1'b0,
    output wire                    idle,
    output reg                     bid_valid = 1'b0,
    output reg  [LADDER_BITS-1:0]  bid_index = 0,
    output reg  [31:0]             bid_size = 32'd0,
    output reg                     ask_valid = 1'b0,
    output reg  [LADDER_BITS-1:0]  ask_index = 0,
    output reg  [31:0]             ask_size = 32'd0,
    output wire [ADDRESS_BITS-1:0] address,
    output reg                     write_enable = 1'b0,
    output reg  [31:0]             write_data = 32'd0,
    input  wire [31:0]             read_data
);
  localparam [1:0] SET = 2'd0, CLEAR = 2'd1, BELOW = 2'd2, ABOVE = 2'd3;

  localparam [3:0] IDLE = 4'd0, WAIT = 4'd1, UPDATE = 4'd2, FIND_WAIT = 4'd3,
                   READ_CHECK = 4'd5, FINISH = 4'd6,
                   START_CLEAR = 4'd7, WAIT_CLEAR = 4'd8;

  reg [3:0]             state = IDLE;
  reg                   taking = 1'b0;   // the operation subtracts
  reg                   ask_side = 1'b0;
  reg [LADDER_BITS-1:0] index = 0;       // the level, then the next level
  reg [31:0]            amount = 32'd0;
  reg [ADDRESS_BITS-1:0] read_address = 0;
  // The read of the adjacent level: 2 to set the address after the write
  // of the empty level, 1 while the memory reads, 0 when <read_data> holds
  // its size.
  reg [1:0]              adjacent_step = 2'd0;

  wire                   bitmap_idle;
  wire                   bitmap_done;
  wire                   bitmap_found;
  wire [LADDER_BITS-1:0] bitmap_found_index;

  // In UPDATE: the new size of the level, and the change of its bit.
  wire [31:0] new_size = taking ? read_data - amount : read_data + amount;
  wire        is_best = ask_side ? ask_valid && index == ask_index
                                 : bid_valid && index == bid_index;
  wire        updating = state == UPDATE && bitmap_idle;
  wire        emptied = taking && new_size == 32'd0;
  wire        search = emptied && is_best;
  wire        filled = !taking && read_data == 32'd0;
  wire [1:0]  bitmap_op = search ? (ask_side ? ABOVE : BELOW)
                        : emptied ? CLEAR : SET;

  // The level of a search result goes to the memory at once.
  wire found_now = state == FIND_WAIT && bitmap_done && bitmap_found;
  wire [LADDER_BITS-1:0] adjacent = ask_side ? index + 1'b1 : index - 1'b1;

  assign address = found_now ? {ask_side, bitmap_found_index} : read_address;
  assign idle = state == IDLE && bitmap_idle;

  level_bitmap #(.LADDER_BITS(LADDER_BITS)) bitmap (
      .clk        (clk),
      .start      (updating && (emptied || filled)),
      .op         (bitmap_op),
      .side       (ask_side),
      .index      (index),
      .clear_all  (state == START_CLEAR && bitmap_idle),
      .idle       (bitmap_idle),
      .done       (bitmap_done),
      .found      (bitmap_found),
      .found_index(bitmap_found_index)
  );

  always @(posedge clk) begin
    done         <= 1'b0;
    write_enable <= 1'b0;
    case (state)
      IDLE: begin
        if (clear) begin
          bid_valid <= 1'b0;
          ask_valid <= 1'b0;
          state     <= START_CLEAR;
        end else if (start) begin
          taking   <= subtract;
          ask_side <= sell;
          index    <= level_index;
          amount   <= shares;
          read_address <= {sell, level_index};
          state    <= WAIT;
        end
      end
      WAIT: state <= UPDATE;
      UPDATE: begin
        if (updating) begin
          write_enable <= 1'b1;
          write_data   <= new_size;
          if (search) begin
            adjacent_step <= 2'd2;
            state         <= FIND_WAIT;
          end
          else if (taking) take_from_best();
          else add_to_best();
        end
      end
      FIND_WAIT: begin
        // The write of the empty level is at the first clock edge here.
        if (adjacent_step == 2'd2) read_address <= {ask_side, adjacent};
        if (adjacent_step != 2'd0) adjacent_step <= adjacent_step - 2'd1;
        if (adjacent_step == 2'd0 && read_data != 32'd0) begin
          set_best(adjacent, read_data);
        end else if (bitmap_done) begin
          if (bitmap_found) begin
            index        <= bitmap_found_index;
            read_address <= {ask_side, bitmap_found_index};
            state        <= READ_CHECK;
          end else begin
            if (ask_side) ask_valid <= 1'b0;
            else bid_valid <= 1'b0;
            state <= FINISH;
          end
        end
      end
      READ_CHECK: set_best(index, read_data);
      START_CLEAR: if (bitmap_idle) state <= WAIT_CLEAR;
      WAIT_CLEAR: if (bitmap_idle) state <= IDLE;
      default: begin  // FINISH
        done  <= 1'b1;
        state <= IDLE;
      end
    endcase
  end

  task add_to_best;
    begin
      state <= FINISH;
      if (ask_side) begin
        if (!ask_valid || index <= ask_index) set_best(index, new_size);
      end else begin
        if (!bid_valid || index >= bid_index) set_best(index, new_size);
      end
    end
  endtask

  // A level that is not the best, or a best level that keeps shares.
  task take_from_best;
    begin
      state <= FINISH;
      if (is_best) set_best(index, new_size);
    end
  endtask

  task set_best(input [LADDER_BITS-1:0] best_index, input [31:0] size);
    begin
      if (ask_side) begin
        ask_valid <= 1'b1;
        ask_index <= best_index;
        ask_size  <= size;
      end else begin
        bid_valid <= 1'b1;
        bid_index <= best_index;
        bid_size  <= size;
      end
      state <= FINISH;
    end
  endtask
endmodule
