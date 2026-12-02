// book_pipeline with 32 order slots (SLOT_BITS 5), ladders of 64 ticks
// (LADDER_BITS 6) and a capacity of 12 orders, as book::Config{1, 100, 64,
// 12}.  Each memory gives a word one clock cycle after its address, as an
// SPRAM block does, and starts with a pattern that is not zero.
// test_book_pipeline.cpp uses the same sizes.
module book_pipeline_tb (
    input  wire       clk,
    input  wire       in_valid,
    input  wire [7:0] in_byte,
    output wire       out_valid,
    output wire [7:0] out_byte,
    input  wire       out_ready,
    output wire       overflow
);
  reg  [31:0] table_memory [0:127];
  reg  [31:0] table_read = 32'd0;
  wire [6:0]  table_address;
  wire        table_write;
  wire [31:0] table_data;
  reg  [31:0] ladder_memory [0:127];
  reg  [31:0] ladder_read = 32'd0;
  wire [6:0]  ladder_address;
  wire        ladder_write;
  wire [31:0] ladder_data;

  // An SPRAM block does not start with zeros: the memories start with a
  // pattern, so the engine must clear them.
  integer i;
  initial begin
    for (i = 0; i < 128; i = i + 1) begin
      table_memory[i]  = 32'hdeadbeef ^ (i * 32'h9e3779b9);
      ladder_memory[i] = 32'h12345678 ^ (i * 32'h85ebca6b);
    end
  end

  always @(posedge clk) begin
    if (table_write) table_memory[table_address] <= table_data;
    table_read <= table_memory[table_address];
    if (ladder_write) ladder_memory[ladder_address] <= ladder_data;
    ladder_read <= ladder_memory[ladder_address];
  end

  book_pipeline #(
      .SLOT_BITS  (5),
      .LADDER_BITS(6),
      .CAPACITY   (12)
  ) dut (
      .clk           (clk),
      .in_valid      (in_valid),
      .in_byte       (in_byte),
      .out_valid     (out_valid),
      .out_byte      (out_byte),
      .out_ready     (out_ready),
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
endmodule
