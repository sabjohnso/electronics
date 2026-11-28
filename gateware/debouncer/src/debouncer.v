// Removes the contact bounce of a switch or a button.  <out> changes to the
// level of <in> only after <in> keeps that level for STABLE_CYCLES clock
// cycles.  A synchronizer brings <in> into the clock domain of <clk> first,
// so that <out> follows a stable input after STABLE_CYCLES + 2 cycles.
//
// <out> and the synchronizer start high, the idle level of an input with a
// pull-up resistor.
module debouncer #(
    parameter integer STABLE_CYCLES = 1
) (
    input  wire clk,
    input  wire in,
    output reg  out = 1'b1
);
  localparam integer COUNT_WIDTH = $clog2(STABLE_CYCLES + 1);
  localparam integer LAST = STABLE_CYCLES - 1;
  localparam [COUNT_WIDTH-1:0] LAST_COUNT = LAST[COUNT_WIDTH-1:0];

  wire in_sync;
  reg [COUNT_WIDTH-1:0] count = 0;  // cycles that in_sync differs from out

  synchronizer input_sync (
      .clk(clk),
      .in (in),
      .out(in_sync)
  );

  always @(posedge clk) begin
    if (in_sync == out) begin
      count <= 0;
    end else if (count == LAST_COUNT) begin
      count <= 0;
      out   <= in_sync;
    end else begin
      count <= count + 1'b1;
    end
  end
endmodule
