// The ILI9341 stream for the default display of 240 x 320 pixels, with a
// wait of 50 clock cycles.  The colour of pixel (x, y) is the low 16 bits of
// y * 240 + x.  test_ili9341_display.cpp uses the same values.  A height
// above 256 gives the last page address a high byte that is not zero.
module ili9341_display_tb (
    input  wire       clk,
    input  wire       ready,
    output wire       valid,
    output wire       dc,
    output wire [7:0] data
);
  wire [8:0] x;
  wire [8:0] y;
  wire [15:0] colour = {7'd0, y} * 16'd240 + {7'd0, x};

  ili9341 #(.WAIT_CYCLES(50)) dut (
      .clk(clk),
      .valid(valid),
      .dc(dc),
      .data(data),
      .ready(ready),
      .x(x),
      .y(y),
      .colour(colour),
      .frame_done()
  );
endmodule
