// A square wave: <out> starts low and changes after each HALF_PERIOD
// rising edges of <clk>.
module blinker #(
    parameter integer HALF_PERIOD = 1
) (
    input  wire clk,
    output reg  out = 1'b0
);
  localparam integer COUNT_WIDTH = $clog2(HALF_PERIOD + 1);
  localparam integer LAST = HALF_PERIOD - 1;
  localparam [COUNT_WIDTH-1:0] LAST_COUNT = LAST[COUNT_WIDTH-1:0];

  reg [COUNT_WIDTH-1:0] count = 0;

  always @(posedge clk) begin
    if (count == LAST_COUNT) begin
      count <= 0;
      out   <= ~out;
    end else begin
      count <= count + 1'b1;
    end
  end
endmodule
