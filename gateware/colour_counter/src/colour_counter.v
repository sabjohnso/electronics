// The 8 colours of an RGB LED with on/off channels, one step at each pulse.
// <colour> starts at 0 and increases by 1, modulo 8, at each rising edge of
// <clk> with <advance> high.  Bit 0 is red, bit 1 is green and bit 2 is
// blue; a 1 turns the channel on, as for colour_step.
module colour_counter (
    input  wire       clk,
    input  wire       advance,
    output reg  [2:0] colour = 3'd0
);
  always @(posedge clk) begin
    if (advance) begin
      colour <= colour + 3'd1;
    end
  end
endmodule
