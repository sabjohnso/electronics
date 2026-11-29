// The eight colour bars of icesugar-tftlcd move across the POM-TFTLCD
// display, 8 pixels after each frame.  Connect the display connector of the
// module (J2) to PMOD2 of the iCESugar, as for icesugar-tftlcd.
module top (
    input  wire clk,       // 12 MHz
    output wire pmod2_12,  // CS (J2 pin 1), low selects the display
    output wire pmod2_11,  // MOSI (J2 pin 2)
    output wire pmod2_9,   // SCK (J2 pin 4), 6 MHz
    output wire pmod2_3    // D/C (J2 pin 10), high for data
);
  wire [8:0]  x;
  wire [8:0]  y;
  wire [8:0]  column;
  wire [15:0] colour;
  wire        frame_done;

  // The pattern moves only between two frames.
  scroller #(
      .WIDTH(240),
      .STEP(8)
  ) scroll (
      .clk(clk),
      .advance(frame_done),
      .x(x),
      .column(column)
  );

  colour_bars bars (
      .x(column),
      .colour(colour)
  );

  ili9341_display #(.REPEAT(1)) screen (
      .clk       (clk),
      .x         (x),
      .y         (y),
      .colour    (colour),
      .frame_done(frame_done),
      .cs_n      (pmod2_12),
      .sck       (pmod2_9),
      .mosi      (pmod2_11),
      .dc        (pmod2_3)
  );
endmodule
