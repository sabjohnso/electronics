// cek with an image memory of 8192 words, which the test loads through
// <load_we>, and a heap of HEAP_CELLS cells.  Both memories give the word
// at an address one clock cycle after the address, as the block RAM and
// the SPRAM of the iCE40UP5K do.  test_cek.cpp uses the same HEAP_CELLS.
module cek_tb #(
    parameter integer HEAP_CELLS = 4096
) (
    input  wire        clk,
    input  wire        load_we,
    input  wire [12:0] load_addr,
    input  wire [15:0] load_data,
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

  reg  [15:0] image [0:8191];
  reg  [15:0] image_data;
  wire [12:0] image_addr;

  reg  [15:0] heap [0:HEAP_WORDS-1];
  reg  [15:0] heap_rdata;
  wire [HEAP_ADDR_WIDTH-1:0] heap_addr;
  wire        heap_we;
  wire [15:0] heap_wdata;

  always @(posedge clk) begin
    if (load_we) image[load_addr] <= load_data;
    image_data <= image[image_addr];
  end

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
