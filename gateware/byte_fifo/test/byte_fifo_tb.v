// byte_fifo with 8 places (DEPTH_BITS 3).  test_byte_fifo.cpp uses the
// same size.
module byte_fifo_tb (
    input  wire       clk,
    input  wire       in_valid,
    input  wire [7:0] in_data,
    input  wire       read_enable,
    output wire       empty,
    output wire       out_valid,
    output wire [7:0] out_data,
    output wire       overflow
);
  byte_fifo #(.DEPTH_BITS(3)) dut (
      .clk        (clk),
      .in_valid   (in_valid),
      .in_data    (in_data),
      .read_enable(read_enable),
      .empty      (empty),
      .out_valid  (out_valid),
      .out_data   (out_data),
      .overflow   (overflow)
  );
endmodule
