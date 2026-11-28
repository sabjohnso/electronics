// Serial Peripheral Interface (SPI) transmitter, mode 0, most significant
// bit first.  The serial clock (SCK) idles low, and the receiver samples the
// data line (MOSI) at the rising edge of SCK.  SCK runs at half the
// frequency of <clk>.
//
// The sender holds <valid>, <dc_in> and <data> until a rising edge of <clk>
// with <ready> high accepts them.  <dc> keeps the accepted <dc_in> for the
// whole byte, for a receiver that reads a data/command line (D/C) with the
// last bit.
module spi_tx (
    input  wire       clk,
    input  wire       valid,
    input  wire       dc_in,
    input  wire [7:0] data,
    output wire       ready,
    output reg        sck   = 1'b0,
    output wire       mosi,
    output reg        dc    = 1'b0
);
  reg       busy  = 1'b0;
  reg [7:0] shift = 8'h00;
  reg [2:0] bit_index = 3'd0;

  assign ready = !busy;
  assign mosi  = shift[7];

  always @(posedge clk) begin
    if (!busy) begin
      if (valid) begin
        shift     <= data;
        dc        <= dc_in;
        bit_index <= 3'd0;
        busy      <= 1'b1;
      end
    end else if (!sck) begin
      sck <= 1'b1;
    end else begin
      sck       <= 1'b0;
      shift     <= {shift[6:0], 1'b0};
      bit_index <= bit_index + 3'd1;
      busy      <= bit_index != 3'd7;
    end
  end
endmodule
