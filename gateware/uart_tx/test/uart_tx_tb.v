// uart_tx sends to uart_rx, both with a bit time of 16 clock cycles.
// test_uart_tx.cpp uses the same value.
module uart_tx_tb (
    input  wire       clk,
    input  wire       valid,
    input  wire [7:0] data,
    output wire       ready,
    output wire       tx,
    output wire [7:0] received,
    output wire       received_valid
);
  uart_tx #(.CLKS_PER_BIT(16)) transmitter (
      .clk  (clk),
      .valid(valid),
      .data (data),
      .ready(ready),
      .tx   (tx)
  );

  uart_rx #(.CLKS_PER_BIT(16)) receiver (
      .clk  (clk),
      .rx   (tx),
      .data (received),
      .valid(received_valid)
  );
endmodule
