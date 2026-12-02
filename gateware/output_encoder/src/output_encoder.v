// The bytes of the outputs of book_engine, as book::encode in libs/book:
//
// - a top of book: 'T', then the bid price, the bid size, the ask price and
//   the ask size, each 4 bytes big-endian (17 bytes);
// - an error: 'R', then the error code (1 byte) and the reference (8 bytes,
//   big-endian), 10 bytes.
//
// The encoder takes an output (<event_valid> and <event_ready> high at a
// clock edge) when it has sent all the bytes of the output before.  It
// gives each byte on <byte_data> with <byte_valid> high, and holds it until
// a clock edge with <byte_ready> high, as uart_tx takes it.
module output_encoder (
    input  wire        clk,
    input  wire        event_valid,
    output wire        event_ready,
    input  wire        event_error,
    input  wire [2:0]  error_code,
    input  wire [63:0] error_reference,
    input  wire [31:0] bid_price,
    input  wire [31:0] bid_size,
    input  wire [31:0] ask_price,
    input  wire [31:0] ask_size,
    output wire        byte_valid,
    output wire [7:0]  byte_data,
    input  wire        byte_ready
);
  localparam integer BITS = 17 * 8;

  reg [BITS-1:0] message = {BITS{1'b0}};  // the next byte at the top
  reg [4:0]      remaining = 5'd0;        // the bytes still to send

  assign event_ready = remaining == 5'd0;
  assign byte_valid  = remaining != 5'd0;
  assign byte_data   = message[BITS-1 -: 8];

  always @(posedge clk) begin
    if (event_valid && event_ready) begin
      if (event_error) begin
        message   <= {"R", 5'd0, error_code, error_reference, 56'd0};
        remaining <= 5'd10;
      end else begin
        message   <= {"T", bid_price, bid_size, ask_price, ask_size};
        remaining <= 5'd17;
      end
    end else if (byte_valid && byte_ready) begin
      message   <= {message[BITS-9:0], 8'd0};
      remaining <= remaining - 5'd1;
    end
  end
endmodule
