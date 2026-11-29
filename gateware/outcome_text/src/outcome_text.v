// Changes an outcome of gateware/cek into its reply line, as
// cek::reply_text in libs/cek/src/cek/wire.hpp: the integer in decimal,
// "function", or "error: " and the reason, then "\r\n".
//
// A high <show> takes <result> (coded as cek::Result) and <value> when no
// line is in progress; the module ignores <show> during a line.  It gives
// the bytes of the line on <data> with <valid> high; the reader takes each
// byte at a rising edge of <clk> with <ready> high.
//
// The decimal digits of an integer take 17 clock cycles before the first
// byte: one double-dabble step for each bit, then the count of the leading
// zeros.  A combinational conversion was the critical path of
// icesugar-cek at 12 MHz.
module outcome_text (
    input  wire        clk,
    input  wire        show,
    input  wire [2:0]  result,
    input  wire [15:0] value,
    input  wire        ready,
    output wire        valid,
    output reg  [7:0]  data
);
  localparam [2:0] INTEGER = 3'd0, FUNCTION = 3'd1, UNBOUND = 3'd2,
                   NOT_A_FUNCTION = 3'd3, NOT_AN_INTEGER = 3'd4,
                   HEAP_FULL = 3'd5, OUT_OF_FUEL = 3'd6;

  // The longest text has 23 characters.
  localparam integer TEXT_BITS = 23 * 8;

  localparam [1:0] IDLE = 2'd0, CONVERT = 2'd1, COUNT_ZEROS = 2'd2,
                   SEND = 2'd3;

  reg [1:0]  state = IDLE;
  reg [2:0]  held_result = 3'd0;
  reg [35:0] shift = 36'd0;       // five decimal digits, then the binary bits
  reg [4:0]  bits_done = 5'd0;
  reg [2:0]  first_digit = 3'd0;  // the first digit that is not a leading 0
  reg [4:0]  position = 5'd0;
  reg [4:0]  body_length = 5'd0;  // the characters before "\r\n"

  wire [19:0] digits = shift[35:16];
  wire [TEXT_BITS-1:0] held_text = text(held_result);
  wire [4:0] held_length = text_length(held_result);

  assign valid = state == SEND;

  always @(posedge clk) begin
    case (state)
      IDLE: begin
        if (show) begin
          held_result <= result;
          shift       <= {20'd0, value};
          bits_done   <= 5'd0;
          position    <= 5'd0;
          body_length <= text_length(result);
          state       <= result == INTEGER ? CONVERT : SEND;
        end
      end
      CONVERT: begin
        shift     <= dabble(shift);
        bits_done <= bits_done + 5'd1;
        if (bits_done == 5'd15) state <= COUNT_ZEROS;
      end
      COUNT_ZEROS: begin
        first_digit <= leading_zeros(digits);
        body_length <= 5'd5 - {2'd0, leading_zeros(digits)};
        state       <= SEND;
      end
      default: begin  // SEND
        if (ready) begin
          if (position == body_length + 5'd1) state <= IDLE;
          else position <= position + 5'd1;
        end
      end
    endcase
  end

  always @(*) begin
    if (position == body_length) begin
      data = 8'h0d;  // carriage return
    end else if (position == body_length + 5'd1) begin
      data = 8'h0a;  // line feed
    end else if (held_result == INTEGER) begin
      data = 8'h30 + {4'd0, digit(digits, first_digit + position[2:0])};
    end else begin
      data = held_text[(held_length - 5'd1 - position) * 8 +: 8];
    end
  end

  // The text for a result that is not an integer, in the low bits.
  function automatic [TEXT_BITS-1:0] text(input [2:0] code);
    case (code)
      FUNCTION:       text = "function";
      UNBOUND:        text = "error: unbound variable";
      NOT_A_FUNCTION: text = "error: not a function";
      NOT_AN_INTEGER: text = "error: not an integer";
      HEAP_FULL:      text = "error: heap full";
      OUT_OF_FUEL:    text = "error: out of fuel";
      default:        text = "error: bad term";
    endcase
  endfunction

  function automatic [4:0] text_length(input [2:0] code);
    case (code)
      FUNCTION:       text_length = 5'd8;
      UNBOUND:        text_length = 5'd23;
      NOT_A_FUNCTION: text_length = 5'd21;
      NOT_AN_INTEGER: text_length = 5'd21;
      HEAP_FULL:      text_length = 5'd16;
      OUT_OF_FUEL:    text_length = 5'd18;
      default:        text_length = 5'd15;
    endcase
  endfunction

  // Digit <index> of <all>, 0 for the most significant one.
  function automatic [3:0] digit(input [19:0] all, input [2:0] index);
    digit = all[(3'd4 - index) * 4 +: 4];
  endfunction

  // The number of leading zero digits, at most 4, so that 0 has one digit.
  function automatic [2:0] leading_zeros(input [19:0] all);
    if (all[19:16] != 4'd0) leading_zeros = 3'd0;
    else if (all[15:12] != 4'd0) leading_zeros = 3'd1;
    else if (all[11:8] != 4'd0) leading_zeros = 3'd2;
    else if (all[7:4] != 4'd0) leading_zeros = 3'd3;
    else leading_zeros = 3'd4;
  endfunction

  // One step of the double-dabble method: add 3 to each decimal digit of 5
  // or more, then shift the next binary bit into the digits.  After 16
  // steps, the top 20 bits are the five decimal digits of the 16 bits.
  function automatic [35:0] dabble(input [35:0] previous);
    reg [35:0] adjusted;
    integer digit_index;
    begin
      adjusted = previous;
      for (digit_index = 0; digit_index < 5; digit_index = digit_index + 1)
        if (adjusted[16 + digit_index * 4 +: 4] >= 4'd5)
          adjusted[16 + digit_index * 4 +: 4] =
              adjusted[16 + digit_index * 4 +: 4] + 4'd3;
      dabble = adjusted << 1;
    end
  endfunction
endmodule
