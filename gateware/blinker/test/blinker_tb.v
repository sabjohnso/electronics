// The blinker with a half period of 5 clock cycles, so that a test sees
// many toggles in few cycles.  test_blinker.cpp uses the same value.
module blinker_tb (
    input  wire clk,
    output wire out
);
  blinker #(.HALF_PERIOD(5)) dut (
      .clk(clk),
      .out(out)
  );
endmodule
