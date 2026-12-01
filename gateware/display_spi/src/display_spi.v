// The output stage to a display controller on a write-only SPI bus with a
// data/command line, for example the ILI9341 of the POM-TFTLCD.  spi_tx
// sends each byte (mode 0, SCK at half the frequency of <clk>).
//
// The chip select <cs_n> is high for the first SELECT_DELAY clock cycles
// after the start, and then stays low, so that the display is always
// selected.  A high chip select makes the ILI9341 start its serial input
// at a byte boundary, so a change of the pins before the start (for example
// while the board loads the bitstream) cannot shift the bytes.  <ready> is
// low during these cycles, so that <cs_n> is low before the first edge of
// <sck>.
//
// The sender holds <valid>, <dc_in> and <data> until a rising edge of <clk>
// with <ready> high accepts them, as for spi_tx.
module display_spi #(
    parameter integer SELECT_DELAY = 16
) (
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
  localparam integer COUNT_WIDTH = $clog2(SELECT_DELAY + 1);
  localparam [COUNT_WIDTH-1:0] LAST = SELECT_DELAY[COUNT_WIDTH-1:0];

  reg [COUNT_WIDTH-1:0] start_count = 0;
  wire                  selected = start_count == LAST;
  wire                  spi_ready;

  always @(posedge clk) begin
    if (!selected) start_count <= start_count + 1'b1;
  end

  spi_tx spi (
      .clk(clk),
      .valid(valid && selected),
      .dc_in(dc_in),
      .data(data),
      .ready(spi_ready),
      .sck(sck),
      .mosi(mosi),
      .dc(dc)
  );

  assign ready = spi_ready && selected;
  assign cs_n  = !selected;
endmodule
