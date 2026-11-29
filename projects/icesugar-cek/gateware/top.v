// The CEK machine of gateware/cek on the iCESugar.  The computer sends a
// term image over the serial port (/dev/ttyACM0, 115200 baud) in the frame
// format of libs/cek/src/cek/wire.hpp; the FPGA evaluates it and sends
// back one line with the outcome.  The blue LED is on while the machine
// runs.  client/ builds cek-run, which does both sides of the exchange.
//
// The serial port needs the two caps of J5 (pins 4 and 6 of the FPGA).
module top (
    input  wire clk,          // 12 MHz
    input  wire uart_rx,      // from the computer
    output wire uart_tx,      // to the computer
    output wire led_red_n,    // low turns the channel on
    output wire led_green_n,
    output wire led_blue_n
);
  // 104 cycles of 12 MHz are one bit at 115 385 baud, 0.2 % above 115 200.
  localparam integer CLKS_PER_BIT = 104;

  // At most 10 000 000 transitions, about 10 s: then "error: out of fuel".
  localparam [31:0] FUEL = 32'd10_000_000;

  // The receiver and the image loader.  The loader takes no bytes while
  // the machine runs.
  wire [7:0]  rx_data;
  wire        rx_valid;
  wire        load_we;
  wire [12:0] load_addr;
  wire [15:0] load_data;
  wire [13:0] image_size;
  wire        loaded;

  uart_rx #(.CLKS_PER_BIT(CLKS_PER_BIT)) receiver (
      .clk  (clk),
      .rx   (uart_rx),
      .data (rx_data),
      .valid(rx_valid)
  );

  image_loader loader (
      .clk         (clk),
      .byte_valid  (rx_valid && !busy),
      .byte_data   (rx_data),
      .write_enable(load_we),
      .write_addr  (load_addr),
      .write_data  (load_data),
      .image_size  (image_size),
      .loaded      (loaded)
  );

  // The machine and its memories: one SPRAM block for the image, two for
  // the heap.  The image memory takes the address of the loader while the
  // machine is idle.
  wire        busy;
  wire        done;
  wire [2:0]  result;
  wire [15:0] value;
  wire [12:0] image_addr;
  wire [15:0] image_data;
  wire [14:0] heap_addr;
  wire        heap_we;
  wire [15:0] heap_wdata;
  wire [15:0] heap_rdata;

  SB_SPRAM256KA image_memory (
      .ADDRESS   ({1'b0, busy ? image_addr : load_addr}),
      .DATAIN    (load_data),
      .MASKWREN  (4'b1111),
      .WREN      (load_we),
      .CHIPSELECT(1'b1),
      .CLOCK     (clk),
      .STANDBY   (1'b0),
      .SLEEP     (1'b0),
      .POWEROFF  (1'b1),
      .DATAOUT   (image_data)
  );

  // Cells 0 to 4095 are in heap_low, cells 4096 to 8191 in heap_high:
  // address bit 14 selects the block.  The read data comes one clock cycle
  // after the address, so the selection of the read data is one cycle late.
  wire        heap_in_high = heap_addr[14];
  reg         read_from_high = 1'b0;
  wire [15:0] heap_low_data;
  wire [15:0] heap_high_data;

  always @(posedge clk) read_from_high <= heap_in_high;

  assign heap_rdata = read_from_high ? heap_high_data : heap_low_data;

  SB_SPRAM256KA heap_low (
      .ADDRESS   (heap_addr[13:0]),
      .DATAIN    (heap_wdata),
      .MASKWREN  (4'b1111),
      .WREN      (heap_we && !heap_in_high),
      .CHIPSELECT(1'b1),
      .CLOCK     (clk),
      .STANDBY   (1'b0),
      .SLEEP     (1'b0),
      .POWEROFF  (1'b1),
      .DATAOUT   (heap_low_data)
  );

  SB_SPRAM256KA heap_high (
      .ADDRESS   (heap_addr[13:0]),
      .DATAIN    (heap_wdata),
      .MASKWREN  (4'b1111),
      .WREN      (heap_we && heap_in_high),
      .CHIPSELECT(1'b1),
      .CLOCK     (clk),
      .STANDBY   (1'b0),
      .SLEEP     (1'b0),
      .POWEROFF  (1'b1),
      .DATAOUT   (heap_high_data)
  );

  // 8192 cells of 4 words fill two SPRAM blocks.  The collector uses two
  // halves of 4095 cells.
  cek #(.HEAP_CELLS(8192)) machine (
      .clk       (clk),
      .start     (loaded),
      .fuel      (FUEL),
      .image_size(image_size),
      .image_addr(image_addr),
      .image_data(image_data),
      .heap_addr (heap_addr),
      .heap_we   (heap_we),
      .heap_wdata(heap_wdata),
      .heap_rdata(heap_rdata),
      .busy      (busy),
      .done      (done),
      .result    (result),
      .value     (value)
  );

  // The outcome as a line of text, to the computer.
  wire       tx_valid;
  wire [7:0] tx_data;
  wire       tx_ready;

  outcome_text text (
      .clk   (clk),
      .show  (done),
      .result(result),
      .value (value),
      .ready (tx_ready),
      .valid (tx_valid),
      .data  (tx_data)
  );

  uart_tx #(.CLKS_PER_BIT(CLKS_PER_BIT)) transmitter (
      .clk  (clk),
      .valid(tx_valid),
      .data (tx_data),
      .ready(tx_ready),
      .tx   (uart_tx)
  );

  assign led_red_n   = 1'b1;
  assign led_green_n = 1'b1;
  assign led_blue_n  = !busy;
endmodule
