// SPI (Serial Peripheral Interface) master, mode 0, for one byte at a time
// in both directions: it sends <data> on <mosi> and receives a byte on
// <miso> at the same time, most significant bit first.  SCK idles low, and
// each SCK phase lasts HALF_CYCLES cycles of <clk>.  The master changes
// MOSI after each falling edge and reads MISO at each rising edge of SCK.
// Chip select is not part of this module: a transaction of several bytes
// needs one chip select for all of them.
//
// The sender holds <valid> and <data> until a rising edge of <clk> with
// <ready> high accepts them.  After the byte, <received> holds the byte
// from the slave and <received_valid> is high for one clock cycle.
module spi_master #(
    parameter integer HALF_CYCLES = 4
) (
    input  wire       clk,
    input  wire       valid,
    input  wire [7:0] data,
    output wire       ready,
    output reg  [7:0] received = 8'd0,
    output reg        received_valid = 1'b0,
    output reg        sck = 1'b0,
    output wire       mosi,
    input  wire       miso
);
  localparam integer COUNT_WIDTH = $clog2(HALF_CYCLES + 1);
  localparam integer LAST = HALF_CYCLES - 1;
  localparam [COUNT_WIDTH-1:0] LAST_COUNT = LAST[COUNT_WIDTH-1:0];

  reg                   busy = 1'b0;
  reg [7:0]             out_shift = 8'd0;
  reg [7:0]             in_shift = 8'd0;
  reg [2:0]             bit_index = 3'd0;
  reg [COUNT_WIDTH-1:0] count = 0;

  wire phase_end = count == LAST_COUNT;

  assign ready = !busy;
  assign mosi  = out_shift[7];

  always @(posedge clk) begin
    received_valid <= 1'b0;
    if (!busy) begin
      if (valid) begin
        busy      <= 1'b1;
        out_shift <= data;
        bit_index <= 3'd0;
        count     <= 0;
      end
    end else if (!phase_end) begin
      count <= count + 1'b1;
    end else begin
      count <= 0;
      sck   <= !sck;
      if (!sck) begin
        // Rising edge: read MISO.
        in_shift <= {in_shift[6:0], miso};
      end else if (bit_index == 3'd7) begin
        // Falling edge after the last bit.
        busy           <= 1'b0;
        received       <= in_shift;
        received_valid <= 1'b1;
      end else begin
        // Falling edge: the next bit on MOSI.
        out_shift <= {out_shift[6:0], 1'b0};
        bit_index <= bit_index + 3'd1;
      end
    end
  end
endmodule
