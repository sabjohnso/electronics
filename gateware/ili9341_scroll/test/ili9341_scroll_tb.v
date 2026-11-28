// ili9341_scroll for a scroll area of 5 lines and a period of 20 clock
// cycles.  test_ili9341_scroll.cpp uses the same values.
module ili9341_scroll_tb (
    input  wire       clk,
    input  wire       start,
    input  wire       ready,
    output wire       valid,
    output wire       dc,
    output wire [7:0] data,
    output wire       active
);
  ili9341_scroll #(
      .HEIGHT(5),
      .PERIOD_CYCLES(20)
  ) dut (
      .clk(clk),
      .start(start),
      .ready(ready),
      .valid(valid),
      .dc(dc),
      .data(data),
      .active(active)
  );
endmodule
