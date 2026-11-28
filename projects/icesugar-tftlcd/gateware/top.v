// The POM-TFTLCD display shows eight colour bars.  Connect the display
// connector of the module (J2) to PMOD2 of the iCESugar.
//
// J2 of the module: pin 1 CS, pin 2 MOSI, pin 4 SCK, pin 10 D/C
// (schematic/pmod-tftlcd-v1.1.pdf in https://github.com/wuxx/icesugar).
// The module numbers J2 in mirror image to the PMOD connector of the
// board: pin n of J2 is pin 13 - n of PMOD2.  A simulation of the vendor
// demo (demo/MuraxSoC_pmod_tftlcd.bin) drives these same PMOD2 pins.
// The module has no connection for the data output of the display.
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
  wire        valid;
  wire        ready;
  wire        dc;
  wire [7:0]  data;

  colour_bars bars (
      .x(x),
      .colour(colour)
  );

  // 1 800 000 cycles of 12 MHz are 150 ms, more than the 120 ms that the
  // data sheet requires after the reset and after the sleep out.
  ili9341 #(.WAIT_CYCLES(1_800_000)) display (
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
