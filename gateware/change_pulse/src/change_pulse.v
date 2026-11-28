// Marks each change of a level.  <pulse> is high during each clock cycle in
// which <level> differs from its value in the cycle before.  The first cycle
// has no cycle before it, so it has no pulse, whatever the start level.
//
// A registered <level> (for example the output of debouncer) gives a pulse
// of exactly one cycle for each change.
module change_pulse (
    input  wire clk,
    input  wire level,
    output wire pulse
);
  reg started = 1'b0;  // high after the first rising edge of clk
  reg previous;

  always @(posedge clk) begin
    started  <= 1'b1;
    previous <= level;
  end

  assign pulse = started && level != previous;
endmodule
