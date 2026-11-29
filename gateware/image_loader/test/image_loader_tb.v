// image_loader with at most 8 words.  test_image_loader.cpp uses the same
// value.
module image_loader_tb (
    input  wire        clk,
    input  wire        byte_valid,
    input  wire [7:0]  byte_data,
    output wire        write_enable,
    output wire [12:0] write_addr,
    output wire [15:0] write_data,
    output wire [13:0] image_size,
    output wire        loaded
);
  image_loader #(.MAX_WORDS(8)) dut (
      .clk         (clk),
      .byte_valid  (byte_valid),
      .byte_data   (byte_data),
      .write_enable(write_enable),
      .write_addr  (write_addr),
      .write_data  (write_data),
      .image_size  (image_size),
      .loaded      (loaded)
  );
endmodule
