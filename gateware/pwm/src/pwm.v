// Pulse-width modulation (PWM).  Each period is 2^WIDTH cycles of <clk>.
// In each period, <out> is high for the first <duty> cycles and then low.
// The module reads <duty> at the last cycle of each period, so a change of
// <duty> takes effect in the next period, and no period is cut short.  The
// first period has a duty of 0.
module pwm #(
    parameter integer WIDTH = 8
) (
    input  wire             clk,
    input  wire [WIDTH-1:0] duty,
    output wire             out
);
  reg [WIDTH-1:0] count = 0;
  reg [WIDTH-1:0] period_duty = 0;

  assign out = count < period_duty;

  always @(posedge clk) begin
    count <= count + 1'b1;
    if (count == {WIDTH{1'b1}}) period_duty <= duty;
  end
endmodule
