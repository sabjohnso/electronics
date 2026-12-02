// Finds the messages in a byte stream where each message has a 2-byte
// big-endian length in front of it (libs/itch/src/itch/frame.hpp).  For
// each byte of a message, <out_valid> is high for one clock cycle, one
// cycle after the input byte, with <out_first> on the first byte and
// <out_last> on the last byte.  A frame of length 0 gives no bytes.
module message_framer (
    input  wire       clk,
    input  wire       in_valid,
    input  wire [7:0] in_byte,
    output reg        out_valid = 1'b0,
    output reg  [7:0] out_byte = 8'd0,
    output reg        out_first = 1'b0,
    output reg        out_last = 1'b0
);
  localparam [1:0] LENGTH_HIGH = 2'd0, LENGTH_LOW = 2'd1, BODY = 2'd2;

  reg [1:0]  state = LENGTH_HIGH;
  reg [7:0]  length_high = 8'd0;
  reg [15:0] remaining = 16'd0;  // the bytes of the message after this one
  reg        first = 1'b0;

  wire [15:0] length = {length_high, in_byte};

  always @(posedge clk) begin
    out_valid <= 1'b0;
    if (in_valid) begin
      case (state)
        LENGTH_HIGH: begin
          length_high <= in_byte;
          state       <= LENGTH_LOW;
        end
        LENGTH_LOW: begin
          remaining <= length - 16'd1;
          first     <= 1'b1;
          state     <= length == 16'd0 ? LENGTH_HIGH : BODY;
        end
        default: begin  // BODY
          out_valid <= 1'b1;
          out_byte  <= in_byte;
          out_first <= first;
          out_last  <= remaining == 16'd0;
          first     <= 1'b0;
          remaining <= remaining - 16'd1;
          if (remaining == 16'd0) state <= LENGTH_HIGH;
        end
      endcase
    end
  end
endmodule
