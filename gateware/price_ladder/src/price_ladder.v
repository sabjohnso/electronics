// The price levels of the book: for each side, a ladder of 2^LADDER_BITS
// levels with the total shares at each price, and the best level of each
// side.  The ladders are in a memory of 32-bit words outside the module, at
// the address {sell, index}.  The memory gives the word at <address> one
// clock cycle later on <read_data>.
//
// A <start> pulse adds <shares> to the level <level_index> of the side
// <sell>, or takes them from it if <subtract> is high (at most the shares
// of the level).  <done> is high for one clock cycle at the end.  A <clear>
// pulse, while no operation runs, makes both sides empty; the memory
// outside must then hold zeros.
//
// The best bid is the highest index with shares, the best ask the lowest.
// <bid_valid> and <ask_valid> are low for an empty side.  When the best
// level becomes empty, the module reads the ladder from that level down
// (bids) or up (asks), one level each 3 clock cycles, until it finds a
// level with shares.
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
    output reg                     bid_valid = 1'b0,
    output reg  [LADDER_BITS-1:0]  bid_index = 0,
    output reg  [31:0]             bid_size = 32'd0,
    output reg                     ask_valid = 1'b0,
    output reg  [LADDER_BITS-1:0]  ask_index = 0,
    output reg  [31:0]             ask_size = 32'd0,
    output reg  [ADDRESS_BITS-1:0] address = 0,
    output reg                     write_enable = 1'b0,
    output reg  [31:0]             write_data = 32'd0,
    input  wire [31:0]             read_data
);
  localparam [LADDER_BITS-1:0] LAST = {LADDER_BITS{1'b1}};

  localparam [2:0] IDLE = 3'd0, WAIT = 3'd1, UPDATE = 3'd2, SCAN = 3'd3,
                   SCAN_WAIT = 3'd4, SCAN_CHECK = 3'd5, FINISH = 3'd6;

  reg [2:0]             state = IDLE;
  reg                   taking = 1'b0;   // the operation subtracts
  reg                   ask_side = 1'b0;
  reg [LADDER_BITS-1:0] index = 0;       // the level, then the scan
  reg [31:0]            amount = 32'd0;

  wire [31:0] new_size = taking ? read_data - amount : read_data + amount;

  always @(posedge clk) begin
    done         <= 1'b0;
    write_enable <= 1'b0;
    case (state)
      IDLE: begin
        if (clear) begin
          bid_valid <= 1'b0;
          ask_valid <= 1'b0;
        end
        if (start) begin
          taking   <= subtract;
          ask_side <= sell;
          index    <= level_index;
          amount   <= shares;
          address  <= {sell, level_index};
          state    <= WAIT;
        end
      end
      WAIT: state <= UPDATE;
      UPDATE: begin
        write_enable <= 1'b1;
        write_data   <= new_size;
        if (taking) take_from_best();
        else add_to_best();
      end
      SCAN: begin
        address <= {ask_side, index};
        state   <= SCAN_WAIT;
      end
      SCAN_WAIT: state <= SCAN_CHECK;
      SCAN_CHECK: begin
        if (read_data != 32'd0) set_best(index, read_data);
        else scan_next();
      end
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

  task take_from_best;
    reg is_best;
    begin
      is_best = ask_side ? ask_valid && index == ask_index
                         : bid_valid && index == bid_index;
      state <= FINISH;
      if (is_best) begin
        if (new_size != 32'd0) set_best(index, new_size);
        else scan_next();
      end
    end
  endtask

  // The next level of the search after <index>, or no best level at the
  // end of the ladder.
  task scan_next;
    begin
      if (ask_side ? index == LAST : index == 0) begin
        if (ask_side) ask_valid <= 1'b0;
        else bid_valid <= 1'b0;
        state <= FINISH;
      end else begin
        index <= ask_side ? index + 1'b1 : index - 1'b1;
        state <= SCAN;
      end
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
