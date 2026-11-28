// debouncer with a stable time of 4 clock cycles, so that a test sees short
// and long pulses in few cycles.  test_debouncer.cpp uses the same value.
module debouncer_tb (
    input  wire clk,
    input  wire in,
    output wire out
);
  debouncer #(.STABLE_CYCLES(4)) dut (
      .clk(clk),
      .in (in),
      .out(out)
  );
endmodule
