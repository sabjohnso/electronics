// UART (universal asynchronous receiver-transmitter) transmitter for 8N1
// frames: a low start bit, 8 data bits from the least significant bit,
// and a high stop bit, each CLKS_PER_BIT cycles of <clk>.  The line idles
// high.  It is the opposite of uart_rx.
//
// The sender holds <valid> and <data> until a rising edge of <clk> with
// <ready> high accepts them.  <ready> is low for the CLKS_PER_BIT * 10
// cycles of the frame.
module uart_tx #(
    parameter integer CLKS_PER_BIT = 104
) (
    input  wire       clk,
    input  wire       valid,
    input  wire [7:0] data,
    output wire       ready,
    output wire       tx
);
  localparam integer COUNT_WIDTH = $clog2(CLKS_PER_BIT + 1);
  localparam integer LAST = CLKS_PER_BIT - 1;
  localparam [COUNT_WIDTH-1:0] LAST_COUNT = LAST[COUNT_WIDTH-1:0];

  reg                   busy = 1'b0;
  reg [9:0]             frame = 10'h3ff;  // the bits to send, first in bit 0
  reg [3:0]             bits_left = 4'd0;
  reg [COUNT_WIDTH-1:0] count = 0;

  assign ready = !busy;
  assign tx    = busy ? frame[0] : 1'b1;

  always @(posedge clk) begin
    if (!busy) begin
      if (valid) begin
        busy      <= 1'b1;
        frame     <= {1'b1, data, 1'b0};
        bits_left <= 4'd10;
        count     <= 0;
      end
    end else if (count == LAST_COUNT) begin
      count     <= 0;
      frame     <= {1'b1, frame[9:1]};
      bits_left <= bits_left - 4'd1;
      busy      <= bits_left != 4'd1;
    end else begin
      count <= count + 1'b1;
    end
  end
endmodule
