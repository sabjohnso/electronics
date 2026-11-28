// The POM-TFTLCD display shows eight colour bars.  Connect the display
// connector of the module (J2) to PMOD2 of the iCESugar.
//
// J2 of the module: pin 1 CS, pin 2 MOSI, pin 4 SCK, pin 11 D/C
// (schematic/pmod-tftlcd-v1.1.pdf in https://github.com/wuxx/icesugar).
// The module has no connection for the data output of the display.
module top (
    input  wire clk,       // 12 MHz
    output wire pmod2_1,   // CS, low selects the display
    output wire pmod2_2,   // MOSI
    output wire pmod2_4,   // SCK, 6 MHz
    output wire pmod2_11   // D/C, high for data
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
      .colour(colour)
  );

  spi_tx spi (
      .clk(clk),
      .valid(valid),
      .dc_in(dc),
      .data(data),
      .ready(ready),
      .sck(pmod2_4),
      .mosi(pmod2_2),
      .dc(pmod2_11)
  );

  assign pmod2_1 = 1'b0;
endmodule
