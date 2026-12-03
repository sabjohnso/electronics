// price_ladder with ladders of 16 ticks (LADDER_BITS 4) and a memory of 32
// words that gives a word one clock cycle after its address, as an SPRAM
// block does.  <peek_side> and <peek_index> read a level at once.
// test_price_ladder.cpp uses the same size.
module price_ladder_tb (
    input  wire        clk,
    input  wire        start,
    input  wire        clear,
    input  wire        subtract,
    input  wire        sell,
    input  wire [3:0]  level_index,
    input  wire [31:0] shares,
    output wire        done,
    output wire        idle,
    output wire        bid_valid,
    output wire [3:0]  bid_index,
    output wire [31:0] bid_size,
    output wire        ask_valid,
    output wire [3:0]  ask_index,
    output wire [31:0] ask_size,
    input  wire        peek_side,
    input  wire [3:0]  peek_index,
    output wire [31:0] peek_size
);
  reg  [31:0] memory [0:31];
  reg  [31:0] read_data = 32'd0;
  wire [4:0]  address;
  wire        write_enable;
  wire [31:0] write_data;

  integer i;
  initial for (i = 0; i < 32; i = i + 1) memory[i] = 32'd0;

  always @(posedge clk) begin
    if (write_enable) memory[address] <= write_data;
    read_data <= memory[address];
  end

  assign peek_size = memory[{peek_side, peek_index}];

  price_ladder #(.LADDER_BITS(4)) dut (
      .clk         (clk),
      .start       (start),
      .clear       (clear),
      .subtract    (subtract),
      .sell        (sell),
      .level_index (level_index),
      .shares      (shares),
      .done        (done),
      .idle        (idle),
      .bid_valid   (bid_valid),
      .bid_index   (bid_index),
      .bid_size    (bid_size),
      .ask_valid   (ask_valid),
      .ask_index   (ask_index),
      .ask_size    (ask_size),
      .address     (address),
      .write_enable(write_enable),
      .write_data  (write_data),
      .read_data   (read_data)
  );
endmodule
