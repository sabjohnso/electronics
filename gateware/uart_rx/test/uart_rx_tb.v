// uart_rx with a bit time of 32 clock cycles.  test_uart_rx.cpp uses the
// same value.
module uart_rx_tb (
    input  wire       clk,
    input  wire       rx,
    output wire [7:0] data,
    output wire       valid
);
  uart_rx #(.CLKS_PER_BIT(32)) dut (
      .clk(clk),
      .rx(rx),
      .data(data),
      .valid(valid)
  );
endmodule
