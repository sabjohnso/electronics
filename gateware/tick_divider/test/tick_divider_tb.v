// Four tick_dividers by 100 with the same input: 1, 2, 4 and 8 quotient
// bits in each clock cycle.  test_tick_divider.cpp uses the same values.
module tick_divider_tb (
    input  wire        clk,
    input  wire        start,
    input  wire [31:0] dividend,
    output wire [3:0]  ready,
    output wire [31:0] quotient_1,
    output wire [31:0] quotient_2,
    output wire [31:0] quotient_4,
    output wire [31:0] quotient_8,
    output wire [3:0]  exact
);
  tick_divider #(.DIVISOR(100), .STEPS(1)) by_1 (
      .clk(clk), .start(start), .dividend(dividend), .ready(ready[0]),
      .quotient(quotient_1), .exact(exact[0]));
  tick_divider #(.DIVISOR(100), .STEPS(2)) by_2 (
      .clk(clk), .start(start), .dividend(dividend), .ready(ready[1]),
      .quotient(quotient_2), .exact(exact[1]));
  tick_divider #(.DIVISOR(100), .STEPS(4)) by_4 (
      .clk(clk), .start(start), .dividend(dividend), .ready(ready[2]),
      .quotient(quotient_4), .exact(exact[2]));
  tick_divider #(.DIVISOR(100), .STEPS(8)) by_8 (
      .clk(clk), .start(start), .dividend(dividend), .ready(ready[3]),
      .quotient(quotient_8), .exact(exact[3]));
endmodule
