// Receives an image for gateware/cek in the frame format of
// libs/cek/src/cek/wire.hpp: the byte 'L', the number of words (2 bytes,
// high byte first), then each word, high byte first.
//
// Each received word appears on <write_addr> and <write_data> with
// <write_enable> high for one clock cycle, at addresses 0, 1, 2, ...  After
// the last word, <image_size> holds the number of words and <loaded> is
// high for one clock cycle.  The loader ignores the bytes before an 'L'.
// It skips a frame with more than MAX_WORDS words, with all its bytes, and
// writes none of them.
module image_loader #(
    parameter integer MAX_WORDS = 8192
) (
    input  wire        clk,
    input  wire        byte_valid,
    input  wire [7:0]  byte_data,
    output reg         write_enable = 1'b0,
    output reg  [12:0] write_addr = 13'd0,
    output reg  [15:0] write_data = 16'd0,
    output reg  [13:0] image_size = 14'd0,
    output reg         loaded = 1'b0
);
  localparam [7:0] LOAD_COMMAND = 8'h4c;  // 'L'

  localparam [2:0] IDLE = 3'd0, COUNT_HIGH = 3'd1, COUNT_LOW = 3'd2,
                   WORD_HIGH = 3'd3, WORD_LOW = 3'd4, SKIP = 3'd5;

  reg [2:0]  state = IDLE;
  reg [7:0]  high_byte = 8'd0;
  reg [15:0] count = 16'd0;     // the words of the frame
  reg [15:0] index = 16'd0;     // the next word
  reg [16:0] remaining = 17'd0; // the bytes to skip

  wire [15:0] received_count = {high_byte, byte_data};

  always @(posedge clk) begin
    write_enable <= 1'b0;
    loaded       <= 1'b0;
    if (byte_valid) begin
      case (state)
        IDLE: if (byte_data == LOAD_COMMAND) state <= COUNT_HIGH;
        COUNT_HIGH: begin
          high_byte <= byte_data;
          state     <= COUNT_LOW;
        end
        COUNT_LOW: begin
          if (received_count == 16'd0) begin
            image_size <= 14'd0;
            loaded     <= 1'b1;
            state      <= IDLE;
          end else if ({16'd0, received_count} > MAX_WORDS) begin
            remaining <= {received_count, 1'b0};
            state     <= SKIP;
          end else begin
            count <= received_count;
            index <= 16'd0;
            state <= WORD_HIGH;
          end
        end
        WORD_HIGH: begin
          high_byte <= byte_data;
          state     <= WORD_LOW;
        end
        WORD_LOW: begin
          write_enable <= 1'b1;
          write_addr   <= index[12:0];
          write_data   <= {high_byte, byte_data};
          if (index + 16'd1 == count) begin
            image_size <= count[13:0];
            loaded     <= 1'b1;
            state      <= IDLE;
          end else begin
            index <= index + 16'd1;
            state <= WORD_HIGH;
          end
        end
        default: begin  // SKIP
          remaining <= remaining - 17'd1;
          if (remaining == 17'd1) state <= IDLE;
        end
      endcase
    end
  end
endmodule
