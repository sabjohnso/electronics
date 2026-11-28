// The output stage to a display controller on a write-only SPI bus with a
// data/command line, for example the ILI9341 of the POM-TFTLCD.  spi_tx
// sends each byte (mode 0, SCK at half the frequency of <clk>), and the
// chip select <cs_n> stays low, so that the display is always selected.
//
// The sender holds <valid>, <dc_in> and <data> until a rising edge of <clk>
// with <ready> high accepts them, as for spi_tx.
module display_spi (
    input  wire       clk,
    input  wire       valid,
    input  wire       dc_in,
    input  wire [7:0] data,
    output wire       ready,
    output wire       cs_n,
    output wire       sck,
    output wire       mosi,
    output wire       dc
);
  spi_tx spi (
      .clk(clk),
      .valid(valid),
      .dc_in(dc_in),
      .data(data),
      .ready(ready),
      .sck(sck),
      .mosi(mosi),
      .dc(dc)
  );

  assign cs_n = 1'b0;
endmodule
