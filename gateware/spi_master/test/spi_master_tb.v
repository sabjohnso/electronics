// spi_master with SCK phases of 3 clock cycles.  test_spi_master.cpp uses
// the same value.
module spi_master_tb (
    input  wire       clk,
    input  wire       valid,
    input  wire [7:0] data,
    output wire       ready,
    output wire [7:0] received,
    output wire       received_valid,
    output wire       sck,
    output wire       mosi,
    input  wire       miso
);
  spi_master #(.HALF_CYCLES(3)) dut (
      .clk           (clk),
      .valid         (valid),
      .data          (data),
      .ready         (ready),
      .received      (received),
      .received_valid(received_valid),
      .sck           (sck),
      .mosi          (mosi),
      .miso          (miso)
  );
endmodule
