// A triangle wave.  <level> starts at 0, goes up by 1 after each
// STEP_CYCLES rising edges of <clk> until it is 2^WIDTH - 1, then goes down
// by 1 at each step until it is 0, and then starts again.  One full wave is
// 2 x (2^WIDTH - 1) steps.  tick marks the last cycle of each step.
module triangle #(
    parameter integer WIDTH       = 8,
    parameter integer STEP_CYCLES = 1
) (
    input  wire             clk,
    output reg  [WIDTH-1:0] level = 0
);
  localparam [WIDTH-1:0] TOP = {WIDTH{1'b1}};

  wire step_done;
  reg  rising = 1'b1;

  wire [WIDTH-1:0] next_level = rising ? level + 1'b1 : level - 1'b1;

  tick #(.PERIOD_CYCLES(STEP_CYCLES)) step (
      .clk  (clk),
      .pulse(step_done)
  );

  always @(posedge clk) begin
    if (step_done) begin
      level <= next_level;
      if (next_level == TOP) rising <= 1'b0;
      if (next_level == 0) rising <= 1'b1;
    end
  end
endmodule
