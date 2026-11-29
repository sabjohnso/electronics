// A square wave: <out> starts low and changes after each HALF_PERIOD
// rising edges of <clk>.  tick marks the last cycle of each half period.
module blinker #(
    parameter integer HALF_PERIOD = 1
) (
    input  wire clk,
    output reg  out = 1'b0
);
  wire half_done;

  tick #(.PERIOD_CYCLES(HALF_PERIOD)) step (
      .clk  (clk),
      .pulse(half_done)
  );

  always @(posedge clk) begin
    if (half_done) out <= ~out;
  end
endmodule
