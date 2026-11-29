// The POM-TFTLCD display (ILI9341, 240 x 320 pixels) for a pixel source:
// ili9341 makes the byte stream, and display_spi sends it to <cs_n>,
// <sck>, <mosi> and <dc>.  <x> and <y> give the position of the pixel, and
// the pixel source gives its RGB 5-6-5 <colour> in the same clock cycle.
// After the last pixel of a frame, <frame_done> is high for one clock
// cycle.  With REPEAT = 0, the display shows one frame; with REPEAT = 1, it
// shows frame after frame.  WIDTH, HEIGHT and WAIT_CYCLES go to ili9341;
// the defaults are those of the POM-TFTLCD at 12 MHz, and a test can make
// them smaller.
module ili9341_display #(
    parameter integer WIDTH = 240,
    parameter integer HEIGHT = 320,
    // 1 800 000 cycles of 12 MHz are 150 ms, more than the 120 ms that the
    // data sheet requires after the reset and after the sleep out.
    parameter integer WAIT_CYCLES = 1_800_000,
    parameter integer REPEAT = 1
) (
    input  wire        clk,    // 12 MHz
    output wire [8:0]  x,
    output wire [8:0]  y,
    input  wire [15:0] colour,
    output wire        frame_done,
    output wire        cs_n,
    output wire        sck,    // 6 MHz
    output wire        mosi,
    output wire        dc
);
  wire       valid;
  wire       dc_out;
  wire [7:0] data;
  wire       ready;

  ili9341 #(
      .WIDTH      (WIDTH),
      .HEIGHT     (HEIGHT),
      .WAIT_CYCLES(WAIT_CYCLES),
      .REPEAT     (REPEAT)
  ) display (
      .clk       (clk),
      .valid     (valid),
      .dc        (dc_out),
      .data      (data),
      .ready     (ready),
      .x         (x),
      .y         (y),
      .colour    (colour),
      .frame_done(frame_done)
  );

  display_spi display_bus (
      .clk  (clk),
      .valid(valid),
      .dc_in(dc_out),
      .data (data),
      .ready(ready),
      .cs_n (cs_n),
      .sck  (sck),
      .mosi (mosi),
      .dc   (dc)
  );
endmodule
