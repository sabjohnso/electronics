// The ILI9341 stream for a display of 300 x 2 pixels, with a wait of 50
// clock cycles.  The colour of pixel (x, y) is y * 300 + x, so that the
// test can find the pixel of each colour.  test_ili9341.cpp uses the same
// values.  A width above 256 gives the last column address a high byte that
// is not zero.
module ili9341_tb (
    input  wire       clk,
    input  wire       ready,
    output wire       valid,
    output wire       dc,
    output wire [7:0] data
);
  wire [8:0] x;
  wire [8:0] y;
  wire [15:0] colour = {7'd0, y} * 16'd300 + {7'd0, x};

  ili9341 #(
      .WIDTH(300),
      .HEIGHT(2),
      .WAIT_CYCLES(50)
  ) dut (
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
