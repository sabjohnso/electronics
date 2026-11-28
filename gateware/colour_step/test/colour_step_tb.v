// colour_step with a step of 3 clock cycles, so that a test sees all the
// colours in few cycles.  test_colour_step.cpp uses the same value.
module colour_step_tb (
    input  wire       clk,
    output wire [2:0] colour
);
  colour_step #(.STEP_CYCLES(3)) dut (
      .clk(clk),
      .colour(colour)
  );
endmodule
