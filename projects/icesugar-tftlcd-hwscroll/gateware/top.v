// Eight horizontal colour stripes move up the POM-TFTLCD display by one
// line each 10 ms.  The design writes the picture once, and then the
// scroll hardware of the ILI9341 moves it: each step is a command of 3
// bytes.  Connect the display connector of the module (J2) to PMOD2 of the
// iCESugar, as for icesugar-tftlcd.
module top (
    input  wire clk,       // 12 MHz
    output wire pmod2_12,  // CS (J2 pin 1), low selects the display
    output wire pmod2_11,  // MOSI (J2 pin 2)
    output wire pmod2_9,   // SCK (J2 pin 4), 6 MHz
    output wire pmod2_3    // D/C (J2 pin 10), high for data
);
  wire [8:0]  x;
  wire [8:0]  y;
  wire [15:0] colour;
  wire        frame_done;
  wire        scrolling;  // the scroll commands own the bus

  // The bars of colour_bars, along the 320 rows: 8 stripes of 40 rows.
  colour_bars #(.WIDTH(320)) stripes (
      .x(y),
      .colour(colour)
  );

  // The first source: the setup and one frame of the picture.
  wire       picture_valid;
  wire       picture_dc;
  wire [7:0] picture_data;
  wire       picture_ready;

  // 1 800 000 cycles of 12 MHz are 150 ms, more than the 120 ms that the
  // data sheet requires after the reset and after the sleep out.
  ili9341 #(.WAIT_CYCLES(1_800_000)) picture (
      .clk(clk),
      .valid(picture_valid),
      .dc(picture_dc),
      .data(picture_data),
      .ready(picture_ready),
      .x(x),
      .y(y),
      .colour(colour),
      .frame_done(frame_done)
  );

  // The second source: the scroll commands, after the frame.
  wire       scroll_valid;
  wire       scroll_dc;
  wire [7:0] scroll_data;
  wire       scroll_ready;

  // 120 000 cycles of 12 MHz are 10 ms for each line.
  ili9341_scroll #(
      .HEIGHT(320),
      .PERIOD_CYCLES(120_000)
  ) scroll (
      .clk(clk),
      .start(frame_done),
      .ready(scroll_ready),
      .valid(scroll_valid),
      .dc(scroll_dc),
      .data(scroll_data),
      .active(scrolling)
  );

  // The source that owns the bus: the picture until its frame is done,
  // then the scroll commands.
  wire       valid;
  wire       dc;
  wire [7:0] data;
  wire       ready;

  stream_switch bus (
      .select(scrolling),
      .first_valid(picture_valid),
      .first_dc(picture_dc),
      .first_data(picture_data),
      .first_ready(picture_ready),
      .second_valid(scroll_valid),
      .second_dc(scroll_dc),
      .second_data(scroll_data),
      .second_ready(scroll_ready),
      .valid(valid),
      .dc(dc),
      .data(data),
      .ready(ready)
  );

  display_spi display_bus (
      .clk(clk),
      .valid(valid),
      .dc_in(dc),
      .data(data),
      .ready(ready),
      .cs_n(pmod2_12),
      .sck(pmod2_9),
      .mosi(pmod2_11),
      .dc(pmod2_3)
  );
endmodule
