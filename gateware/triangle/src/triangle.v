// A triangle wave.  <level> starts at 0, goes up by 1 after each
// STEP_CYCLES rising edges of <clk> until it is 2^WIDTH - 1, then goes down
// by 1 at each step until it is 0, and then starts again.  One full wave is
// 2 x (2^WIDTH - 1) steps.
module triangle #(
    parameter integer WIDTH       = 8,
    parameter integer STEP_CYCLES = 1
) (
    input  wire             clk,
    output reg  [WIDTH-1:0] level = 0
);
  localparam integer COUNT_WIDTH = $clog2(STEP_CYCLES + 1);
  localparam integer LAST = STEP_CYCLES - 1;
  localparam [COUNT_WIDTH-1:0] LAST_COUNT = LAST[COUNT_WIDTH-1:0];
  localparam [WIDTH-1:0] TOP = {WIDTH{1'b1}};

  reg [COUNT_WIDTH-1:0] count = 0;
  reg rising = 1'b1;

  wire [WIDTH-1:0] next_level = rising ? level + 1'b1 : level - 1'b1;

  always @(posedge clk) begin
    if (count == LAST_COUNT) begin
      count  <= 0;
      level  <= next_level;
      if (next_level == TOP) rising <= 1'b0;
      if (next_level == 0) rising <= 1'b1;
    end else begin
      count <= count + 1'b1;
    end
  end
endmodule
