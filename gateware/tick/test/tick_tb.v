// tick with a period of 5 clock cycles, so that a test sees many pulses in
// few cycles.  test_tick.cpp uses the same value.
module tick_tb (
    input  wire clk,
    output wire pulse
);
  tick #(.PERIOD_CYCLES(5)) dut (
      .clk  (clk),
      .pulse(pulse)
  );
endmodule
