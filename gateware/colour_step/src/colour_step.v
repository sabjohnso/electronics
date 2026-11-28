// The 8 colours of an RGB LED with on/off channels, in turn.  <colour>
// starts at 0 and increases by 1, modulo 8, after each STEP_CYCLES rising
// edges of <clk>.  Bit 0 is red, bit 1 is green and bit 2 is blue; a 1
// turns the channel on.
module colour_step #(
    parameter integer STEP_CYCLES = 1
) (
    input  wire       clk,
    output reg  [2:0] colour = 3'd0
);
  localparam integer COUNT_WIDTH = $clog2(STEP_CYCLES + 1);
  localparam integer LAST = STEP_CYCLES - 1;
  localparam [COUNT_WIDTH-1:0] LAST_COUNT = LAST[COUNT_WIDTH-1:0];

  reg [COUNT_WIDTH-1:0] count = 0;

  always @(posedge clk) begin
    if (count == LAST_COUNT) begin
      count  <= 0;
      colour <= colour + 3'd1;
    end else begin
      count <= count + 1'b1;
    end
  end
endmodule
