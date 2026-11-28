// The ILI9341 stream with REPEAT = 1, for a display of 3 x 2 pixels and a
// wait of 50 clock cycles.  The colour of pixel (x, y) is y * 3 + x.
// test_ili9341_repeat.cpp uses the same values.
module ili9341_repeat_tb (
    input  wire       clk,
    input  wire       ready,
    output wire       valid,
    output wire       dc,
    output wire [7:0] data,
    output wire       frame_done
);
  wire [8:0] x;
  wire [8:0] y;
  wire [15:0] colour = {7'd0, y} * 16'd3 + {7'd0, x};

  ili9341 #(
      .WIDTH(3),
      .HEIGHT(2),
      .WAIT_CYCLES(50),
      .REPEAT(1)
  ) dut (
      .clk(clk),
      .valid(valid),
      .dc(dc),
      .data(data),
      .ready(ready),
      .x(x),
      .y(y),
      .colour(colour),
      .frame_done(frame_done)
  );
endmodule
