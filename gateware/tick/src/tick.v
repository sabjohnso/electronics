// A periodic pulse.  <pulse> is high in the last clock cycle of each period
// of PERIOD_CYCLES cycles, so it is high once in each period.
module tick #(
    parameter integer PERIOD_CYCLES = 1
) (
    input  wire clk,
    output wire pulse
);
  localparam integer COUNT_WIDTH = $clog2(PERIOD_CYCLES + 1);
  localparam integer LAST = PERIOD_CYCLES - 1;
  localparam [COUNT_WIDTH-1:0] LAST_COUNT = LAST[COUNT_WIDTH-1:0];

  reg [COUNT_WIDTH-1:0] count = 0;

  assign pulse = count == LAST_COUNT;

  always @(posedge clk) begin
    if (pulse) begin
      count <= 0;
    end else begin
      count <= count + 1'b1;
    end
  end
endmodule
