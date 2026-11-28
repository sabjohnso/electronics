// A white square of 32 x 32 pixels bounces over the colour bars of the
// POM-TFTLCD display.  The design writes the full picture once.  After
// that, each move writes only the bounding box of the old and the new
// square: 34 x 34 pixels for a step of 2 pixels.  Connect the display
// connector of the module (J2) to PMOD2 of the iCESugar, as for
// icesugar-tftlcd.
module top (
    input  wire clk,       // 12 MHz
    output wire pmod2_12,  // CS (J2 pin 1), low selects the display
    output wire pmod2_11,  // MOSI (J2 pin 2)
    output wire pmod2_9,   // SCK (J2 pin 4), 6 MHz
    output wire pmod2_3    // D/C (J2 pin 10), high for data
);
  localparam integer SIZE = 32;

  // The pixel position comes from the source that owns the bus.
  wire [8:0]  frame_x;
  wire [8:0]  frame_y;
  wire [8:0]  window_x;
  wire [8:0]  window_y;
  wire        updating;  // window_writer owns the bus
  wire [8:0]  x = updating ? window_x : frame_x;
  wire [8:0]  y = updating ? window_y : frame_y;

  // The pixel source: the square over the colour bars.
  wire [15:0] background;
  wire [15:0] colour;
  wire [8:0]  sprite_x;
  wire [8:0]  sprite_y;

  colour_bars bars (
      .x(x),
      .colour(background)
  );

  sprite_overlay #(
      .SIZE(SIZE),
      .COLOUR(16'hffff)
  ) sprite (
      .x(x),
      .y(y),
      .sprite_x(sprite_x),
      .sprite_y(sprite_y),
      .background(background),
      .colour(colour)
  );

  // The first source: the setup and one full frame.
  wire       frame_valid;
  wire       frame_dc;
  wire [7:0] frame_data;
  wire       frame_ready;
  wire       frame_done;

  // 1 800 000 cycles of 12 MHz are 150 ms, more than the 120 ms that the
  // data sheet requires after the reset and after the sleep out.
  ili9341 #(.WAIT_CYCLES(1_800_000)) picture (
      .clk(clk),
      .valid(frame_valid),
      .dc(frame_dc),
      .data(frame_data),
      .ready(frame_ready),
      .x(frame_x),
      .y(frame_y),
      .colour(colour),
      .frame_done(frame_done)
  );

  // The moves: one each 10 ms (120 000 cycles), 2 pixels on each axis.
  wire       window_start;
  wire       window_done;
  wire [8:0] window_x0;
  wire [8:0] window_x1;
  wire [8:0] window_y0;
  wire [8:0] window_y1;

  sprite_mover #(
      .AREA_WIDTH(240),
      .AREA_HEIGHT(320),
      .SIZE(SIZE),
      .STEP(2),
      .PERIOD_CYCLES(120_000)
  ) mover (
      .clk(clk),
      .start(frame_done),
      .window_done(window_done),
      .sprite_x(sprite_x),
      .sprite_y(sprite_y),
      .window_start(window_start),
      .x0(window_x0),
      .x1(window_x1),
      .y0(window_y0),
      .y1(window_y1),
      .active(updating)
  );

  // The second source: the changed window of each move.
  wire       window_valid;
  wire       window_dc;
  wire [7:0] window_data;
  wire       window_ready;

  window_writer writer (
      .clk(clk),
      .start(window_start),
      .x0(window_x0),
      .x1(window_x1),
      .y0(window_y0),
      .y1(window_y1),
      .ready(window_ready),
      .valid(window_valid),
      .dc(window_dc),
      .data(window_data),
      .x(window_x),
      .y(window_y),
      .colour(colour),
      .done(window_done)
  );

  // The bus: the full frame first, then the windows.
  wire       valid;
  wire       dc;
  wire [7:0] data;
  wire       ready;

  stream_switch bus (
      .select(updating),
      .first_valid(frame_valid),
      .first_dc(frame_dc),
      .first_data(frame_data),
      .first_ready(frame_ready),
      .second_valid(window_valid),
      .second_dc(window_dc),
      .second_data(window_data),
      .second_ready(window_ready),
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
