// UART (universal asynchronous receiver-transmitter) receiver for 8N1
// frames: a low start bit, 8 data bits from the least significant bit,
// and a high stop bit, each CLKS_PER_BIT cycles of <clk>.  The line idles
// high.  After each frame with a high stop bit, <data> holds the byte and
// <valid> is high for one clock cycle.
//
// The receiver samples each bit at its middle, so the bit time of the
// transmitter can be a few percent off.  It ignores a low pulse that is
// shorter than half a bit, and a frame with a low stop bit.
module uart_rx #(
    parameter integer CLKS_PER_BIT = 104
) (
    input  wire       clk,
    input  wire       rx,
    output reg  [7:0] data = 8'd0,
    output reg        valid = 1'b0
);
  localparam integer COUNT_WIDTH = $clog2(CLKS_PER_BIT + 1);
  localparam integer LAST_BIT_COUNT = CLKS_PER_BIT - 1;
  localparam integer LAST_HALF_COUNT = CLKS_PER_BIT / 2 - 1;
  localparam [COUNT_WIDTH-1:0] FULL = LAST_BIT_COUNT[COUNT_WIDTH-1:0];
  localparam [COUNT_WIDTH-1:0] HALF = LAST_HALF_COUNT[COUNT_WIDTH-1:0];

  localparam [1:0] IDLE = 2'd0, START = 2'd1, DATA = 2'd2, STOP = 2'd3;

  // Two flip-flops bring the asynchronous line into the clock domain.
  reg [1:0] sync = 2'b11;
  wire line = sync[1];

  reg [1:0]             state = IDLE;
  reg [COUNT_WIDTH-1:0] count = 0;
  reg [2:0]             bit_index = 3'd0;
  reg [7:0]             shift = 8'd0;

  always @(posedge clk) begin
    sync  <= {sync[0], rx};
    valid <= 1'b0;
    case (state)
      IDLE: begin
        count <= 0;
        if (!line) state <= START;
      end
      START:
        if (count == HALF) begin
          count     <= 0;
          bit_index <= 3'd0;
          state     <= line ? IDLE : DATA;
        end else begin
          count <= count + 1'b1;
        end
      DATA:
        if (count == FULL) begin
          count <= 0;
          shift <= {line, shift[7:1]};
          if (bit_index == 3'd7) state <= STOP;
          bit_index <= bit_index + 3'd1;
        end else begin
          count <= count + 1'b1;
        end
      default:  // STOP
        if (count == FULL) begin
          state <= IDLE;
          if (line) begin
            data  <= shift;
            valid <= 1'b1;
          end
        end else begin
          count <= count + 1'b1;
        end
    endcase
  end
endmodule
