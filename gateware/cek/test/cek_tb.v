// Three cek machines with one image memory of 8192 words, which the test
// loads through <load_we>, and heaps of 4096, 64 and 12 cells.  The
// collectors of the small heaps run often.  <heap_select> (0: 4096, 1: 64,
// 2: 12) selects the machine that <start> starts and that the outputs
// show.  All
// memories give the word at an address one clock cycle after the address,
// as the block RAM and the SPRAM of the iCE40UP5K do.  test_cek.cpp uses
// the same sizes.
module cek_tb (
    input  wire        clk,
    input  wire        load_we,
    input  wire [12:0] load_addr,
    input  wire [15:0] load_data,
    input  wire [13:0] image_size,
    input  wire [31:0] fuel,
    input  wire [1:0]  heap_select,
    input  wire        start,
    output wire        busy,
    output wire        done,
    output wire [2:0]  result,
    output wire [15:0] value
);
  reg [15:0] image [0:8191];

  always @(posedge clk) begin
    if (load_we) image[load_addr] <= load_data;
  end

  wire [2:0]  machine_busy, machine_done;
  wire [2:0]  machine_result [0:2];
  wire [15:0] machine_value [0:2];

  machine_with_heap #(.HEAP_CELLS(4096)) large_machine (
      .clk       (clk),
      .image     (image),
      .image_size(image_size),
      .fuel      (fuel),
      .start     (start && heap_select == 2'd0),
      .busy      (machine_busy[0]),
      .done      (machine_done[0]),
      .result    (machine_result[0]),
      .value     (machine_value[0])
  );

  machine_with_heap #(.HEAP_CELLS(64)) small_machine (
      .clk       (clk),
      .image     (image),
      .image_size(image_size),
      .fuel      (fuel),
      .start     (start && heap_select == 2'd1),
      .busy      (machine_busy[1]),
      .done      (machine_done[1]),
      .result    (machine_result[1]),
      .value     (machine_value[1])
  );

  machine_with_heap #(.HEAP_CELLS(12)) tiny_machine (
      .clk       (clk),
      .image     (image),
      .image_size(image_size),
      .fuel      (fuel),
      .start     (start && heap_select == 2'd2),
      .busy      (machine_busy[2]),
      .done      (machine_done[2]),
      .result    (machine_result[2]),
      .value     (machine_value[2])
  );

  wire [1:0] shown = heap_select == 2'd3 ? 2'd0 : heap_select;

  assign busy   = machine_busy[shown];
  assign done   = machine_done[shown];
  assign result = machine_result[shown];
  assign value  = machine_value[shown];
endmodule

// One cek with a read port on the image and a heap of its own.
module machine_with_heap #(
    parameter integer HEAP_CELLS = 4096
) (
    input  wire        clk,
    input  wire [15:0] image [0:8191],
    input  wire [13:0] image_size,
    input  wire [31:0] fuel,
    input  wire        start,
    output wire        busy,
    output wire        done,
    output wire [2:0]  result,
    output wire [15:0] value
);
  localparam integer HEAP_WORDS = HEAP_CELLS * 4;
  localparam integer HEAP_ADDR_WIDTH = $clog2(HEAP_WORDS);

  reg  [15:0] image_data;
  wire [12:0] image_addr;
  reg  [15:0] heap [0:HEAP_WORDS-1];
  reg  [15:0] heap_rdata;
  wire [HEAP_ADDR_WIDTH-1:0] heap_addr;
  wire        heap_we;
  wire [15:0] heap_wdata;

  always @(posedge clk) image_data <= image[image_addr];

  always @(posedge clk) begin
    if (heap_we) heap[heap_addr] <= heap_wdata;
    heap_rdata <= heap[heap_addr];
  end

  cek #(.HEAP_CELLS(HEAP_CELLS)) machine (
      .clk       (clk),
      .start     (start),
      .fuel      (fuel),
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
endmodule
