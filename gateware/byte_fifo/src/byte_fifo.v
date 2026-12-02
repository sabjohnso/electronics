// A FIFO of 2^DEPTH_BITS bytes in a memory that reads at a clock edge, so
// that yosys can put it in an EBR block.
//
// A byte with <in_valid> high goes in at the clock edge.  If the FIFO is
// full, and no read takes a byte in the same cycle, the byte is lost, and
// <overflow> goes high and stays high.  <read_enable> high while <empty> is
// low takes the oldest byte; it comes on <out_data> one clock cycle later,
// with <out_valid> high for one cycle.
module byte_fifo #(
    parameter integer DEPTH_BITS = 9
) (
    input  wire       clk,
    input  wire       in_valid,
    input  wire [7:0] in_data,
    input  wire       read_enable,
    output wire       empty,
    output reg        out_valid = 1'b0,
    output reg  [7:0] out_data = 8'd0,
    output reg        overflow = 1'b0
);
  localparam integer DEPTH = 1 << DEPTH_BITS;
  localparam [DEPTH_BITS:0] FULL = DEPTH[DEPTH_BITS:0];

  reg [7:0]            memory [0:DEPTH-1];
  reg [DEPTH_BITS-1:0] write_place = 0;
  reg [DEPTH_BITS-1:0] read_place = 0;
  reg [DEPTH_BITS:0]   count = 0;

  wire reading = read_enable && count != 0;
  wire writing = in_valid && (count != FULL || reading);

  assign empty = count == 0;

  always @(posedge clk) begin
    out_valid <= reading;
    if (reading) begin
      out_data   <= memory[read_place];
      read_place <= read_place + 1'b1;
    end
    if (writing) begin
      memory[write_place] <= in_data;
      write_place         <= write_place + 1'b1;
    end
    if (in_valid && !writing) overflow <= 1'b1;
    count <= count + {{DEPTH_BITS{1'b0}}, writing} - {{DEPTH_BITS{1'b0}}, reading};
  end
endmodule
