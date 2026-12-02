// order_table with 16 slots (SLOT_BITS 4) and a memory of 64 words that
// gives a word one clock cycle after its address, as an SPRAM block does.
// test_order_table.cpp uses the same size.
module order_table_tb (
    input  wire        clk,
    input  wire        start,
    input  wire [1:0]  op,
    input  wire [63:0] key,
    input  wire        sell_in,
    input  wire [12:0] index_in,
    input  wire [31:0] shares_in,
    output wire        done,
    output wire        found,
    output wire        sell,
    output wire [12:0] index,
    output wire [31:0] shares
);
  reg  [31:0] memory [0:63];
  reg  [31:0] read_data = 32'd0;
  wire [5:0]  address;
  wire        write_enable;
  wire [31:0] write_data;

  integer i;
  initial for (i = 0; i < 64; i = i + 1) memory[i] = 32'd0;

  always @(posedge clk) begin
    if (write_enable) memory[address] <= write_data;
    read_data <= memory[address];
  end

  order_table #(.SLOT_BITS(4)) dut (
      .clk         (clk),
      .start       (start),
      .op          (op),
      .key         (key),
      .sell_in     (sell_in),
      .index_in    (index_in),
      .shares_in   (shares_in),
      .done        (done),
      .found       (found),
      .sell        (sell),
      .index       (index),
      .shares      (shares),
      .address     (address),
      .write_enable(write_enable),
      .write_data  (write_data),
      .read_data   (read_data)
  );
endmodule
