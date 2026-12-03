// The order book of one instrument (stock locate 1) on the FPGA.  The
// computer sends ITCH messages, each with a 2-byte length in front of it,
// over the serial port at 115200 baud (/dev/ttyACM0 through the iCELink).
// The FPGA sends back an output for each change of the top of the book,
// and for each error (libs/book/src/book/output.hpp).  `book-run` sends a
// stream and checks the outputs with libs/book.
//
// The order table (4096 slots, at most 3072 live orders) is in two SPRAM
// blocks side by side, as a memory of 16 384 words of 32 bits.  The two
// ladders (8192 ticks of $0.01 each) are in the other two SPRAM blocks.
// The PLL makes the clock of the design, 21 MHz, from the 12 MHz clock
// of the board.  The registers of the design have no reset, so a clock
// before the PLL locks can leave the book in a wrong state; book-run sends
// a start of messages first, which clears it.  The red LED shows an
// overflow of the input FIFO: the stream came faster than the FPGA could
// send its outputs.  Needs the J5 caps (pins 1-4 and
// 2-3), as icesugar-cek.
module top (
    input  wire clk,          // 12 MHz
    input  wire uart_rx,      // from the computer
    output wire uart_tx,      // to the computer
    output wire led_red_n,    // low turns the channel on
    output wire led_green_n,
    output wire led_blue_n
);
  // 21 MHz / 115200 baud = 182.3 clock cycles for each bit.
  localparam integer CLKS_PER_BIT = 182;

  wire        fast_clk;
  wire        rx_valid;
  wire [7:0]  rx_byte;
  wire        tx_valid;
  wire [7:0]  tx_byte;
  wire        tx_ready;
  wire        overflow;
  wire [13:0] table_address;
  wire        table_write;
  wire [31:0] table_data;
  wire [31:0] table_read;
  wire [13:0] ladder_address;
  wire        ladder_write;
  wire [31:0] ladder_data;
  wire [31:0] ladder_read;

  // 12 MHz x (DIVF + 1) / (2^DIVQ x (DIVR + 1)) = 12 x 56 / 32 = 21 MHz,
  // from icepll -i 12 -o 21.
  SB_PLL40_PAD #(
      .FEEDBACK_PATH("SIMPLE"),
      .DIVR        (4'b0000),
      .DIVF        (7'b0110111),
      .DIVQ        (3'b101),
      .FILTER_RANGE(3'b001)
  ) pll (
      .PACKAGEPIN  (clk),
      .PLLOUTGLOBAL(fast_clk),
      .RESETB      (1'b1),
      .BYPASS      (1'b0)
  );

  uart_rx #(.CLKS_PER_BIT(CLKS_PER_BIT)) receiver (
      .clk  (fast_clk),
      .rx   (uart_rx),
      .data (rx_byte),
      .valid(rx_valid)
  );

  book_pipeline pipeline (
      .clk           (fast_clk),
      .in_valid      (rx_valid),
      .in_byte       (rx_byte),
      .out_valid     (tx_valid),
      .out_byte      (tx_byte),
      .out_ready     (tx_ready),
      .overflow      (overflow),
      .table_address (table_address),
      .table_write   (table_write),
      .table_data    (table_data),
      .table_read    (table_read),
      .ladder_address(ladder_address),
      .ladder_write  (ladder_write),
      .ladder_data   (ladder_data),
      .ladder_read   (ladder_read)
  );

  uart_tx #(.CLKS_PER_BIT(CLKS_PER_BIT)) transmitter (
      .clk  (fast_clk),
      .valid(tx_valid),
      .data (tx_byte),
      .ready(tx_ready),
      .tx   (uart_tx)
  );

  // Each memory: two SPRAM blocks of 16 384 x 16 bits, the low half and the
  // high half of each 32-bit word.
  spram_pair orders (
      .clk       (fast_clk),
      .address   (table_address),
      .write     (table_write),
      .write_data(table_data),
      .read_data (table_read)
  );

  spram_pair levels (
      .clk       (fast_clk),
      .address   (ladder_address),
      .write     (ladder_write),
      .write_data(ladder_data),
      .read_data (ladder_read)
  );

  assign led_red_n   = !overflow;
  assign led_green_n = 1'b1;
  assign led_blue_n  = 1'b1;
endmodule

// 16 384 words of 32 bits in two SB_SPRAM256KA blocks.  The word at
// <address> comes on <read_data> one clock cycle later.
module spram_pair (
    input  wire        clk,
    input  wire [13:0] address,
    input  wire        write,
    input  wire [31:0] write_data,
    output wire [31:0] read_data
);
  SB_SPRAM256KA low (
      .ADDRESS   (address),
      .DATAIN    (write_data[15:0]),
      .MASKWREN  (4'b1111),
      .WREN      (write),
      .CHIPSELECT(1'b1),
      .CLOCK     (clk),
      .STANDBY   (1'b0),
      .SLEEP     (1'b0),
      .POWEROFF  (1'b1),
      .DATAOUT   (read_data[15:0])
  );

  SB_SPRAM256KA high (
      .ADDRESS   (address),
      .DATAIN    (write_data[31:16]),
      .MASKWREN  (4'b1111),
      .WREN      (write),
      .CHIPSELECT(1'b1),
      .CLOCK     (clk),
      .STANDBY   (1'b0),
      .SLEEP     (1'b0),
      .POWEROFF  (1'b1),
      .DATAOUT   (read_data[31:16])
  );
endmodule
