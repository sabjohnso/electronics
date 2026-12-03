// book_engine with 32 order slots (SLOT_BITS 5), ladders of 64 ticks
// (LADDER_BITS 6) and a capacity of 12 orders, as book::Config{1, 100, 64,
// 12}.  Each memory gives a word one clock cycle after its address, as an
// SPRAM block does, and starts with a pattern that is not zero.  test_book_engine.cpp uses the same sizes.
module book_engine_tb (
    input  wire        clk,
    input  wire        probe_valid,
    input  wire        command_valid,
    input  wire [2:0]  command_op,
    input  wire [63:0] order_reference,
    input  wire [63:0] new_reference,
    input  wire        sell,
    input  wire [31:0] shares,
    input  wire [31:0] price,
    output wire        command_ready,
    output wire        event_valid,
    input  wire        event_ready,
    output wire        event_error,
    output wire [2:0]  error_code,
    output wire [63:0] error_reference,
    output wire [31:0] bid_price,
    output wire [31:0] bid_size,
    output wire [31:0] ask_price,
    output wire [31:0] ask_size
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

  book_engine #(
      .SLOT_BITS  (5),
      .LADDER_BITS(6),
      .CAPACITY   (12)
  ) dut (
      .clk            (clk),
      .probe_valid    (probe_valid),
      .command_valid  (command_valid),
      .command_op     (command_op),
      .order_reference(order_reference),
      .new_reference  (new_reference),
      .sell           (sell),
      .shares         (shares),
      .price          (price),
      .command_ready  (command_ready),
      .event_valid    (event_valid),
      .event_ready    (event_ready),
      .event_error    (event_error),
      .error_code     (error_code),
      .error_reference(error_reference),
      .bid_price      (bid_price),
      .bid_size       (bid_size),
      .ask_price      (ask_price),
      .ask_size       (ask_size),
      .table_address  (table_address),
      .table_write    (table_write),
      .table_data     (table_data),
      .table_read     (table_read),
      .ladder_address (ladder_address),
      .ladder_write   (ladder_write),
      .ladder_data    (ladder_data),
      .ladder_read    (ladder_read)
  );
endmodule
