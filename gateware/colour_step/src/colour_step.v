// The 8 colours of an RGB LED with on/off channels, in turn.  <colour>
// starts at 0 and increases by 1, modulo 8, after each STEP_CYCLES rising
// edges of <clk>.  Bit 0 is red, bit 1 is green and bit 2 is blue; a 1
// turns the channel on.
//
// tick marks the last cycle of each step, and colour_counter goes to the
// next colour at that pulse.
module colour_step #(
    parameter integer STEP_CYCLES = 1
) (
    input  wire       clk,
    output wire [2:0] colour
);
  wire step_done;

  tick #(.PERIOD_CYCLES(STEP_CYCLES)) step (
      .clk  (clk),
      .pulse(step_done)
  );

  colour_counter counter (
      .clk    (clk),
      .advance(step_done),
      .colour (colour)
  );
endmodule
