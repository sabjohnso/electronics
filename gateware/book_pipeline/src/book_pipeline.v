// The order book from the bytes of the serial port to the bytes of the
// outputs: byte_fifo, message_framer, itch_parser, book_engine and
// output_encoder.  The memories of book_engine are outside (<table_*>,
// <ladder_*>).
//
// Each input byte (<in_valid>, <in_byte>, as uart_rx gives it) goes into
// the FIFO.  The FIFO gives a byte to the framer only while the engine is
// ready for a command.  Thus the bytes wait in the FIFO while the engine
// searches a ladder or waits for the encoder.  The parser gives the command
// of a message 4 clock cycles after its last byte, and the engine takes it
// at once, so the next message (at least 14 bytes with its length) cannot
// complete before.  If the FIFO is full, <overflow> goes high and stays
// high, and the stream is broken.
//
// <out_valid>, <out_byte> and <out_ready> connect to uart_tx.
module book_pipeline #(
    parameter integer SLOT_BITS = 12,
    parameter integer LADDER_BITS = 13,
    parameter integer CAPACITY = 3072,
    parameter integer FIFO_BITS = 9,
    parameter [15:0] LOCATE = 16'd1
) (
    input  wire                 clk,
    input  wire                 in_valid,
    input  wire [7:0]           in_byte,
    output wire                 out_valid,
    output wire [7:0]           out_byte,
    input  wire                 out_ready,
    output wire                 overflow,
    output wire [SLOT_BITS+1:0] table_address,
    output wire                 table_write,
    output wire [31:0]          table_data,
    input  wire [31:0]          table_read,
    output wire [LADDER_BITS:0] ladder_address,
    output wire                 ladder_write,
    output wire [31:0]          ladder_data,
    input  wire [31:0]          ladder_read
);
  wire        fifo_empty;
  wire        fifo_valid;
  wire [7:0]  fifo_byte;
  wire        framed_valid;
  wire [7:0]  framed_byte;
  wire        framed_first;
  wire        framed_last;
  wire        probe_valid;
  wire        command_valid;
  wire [2:0]  command_op;
  wire [63:0] order_reference;
  wire [63:0] new_reference;
  wire        sell;
  wire [31:0] shares;
  wire [31:0] price;
  wire        command_ready;
  wire        event_valid;
  wire        event_ready;
  wire        event_error;
  wire [2:0]  error_code;
  wire [63:0] error_reference;
  wire [31:0] bid_price;
  wire [31:0] bid_size;
  wire [31:0] ask_price;
  wire [31:0] ask_size;

  wire read = !fifo_empty && command_ready;

  byte_fifo #(.DEPTH_BITS(FIFO_BITS)) bytes_in (
      .clk        (clk),
      .in_valid   (in_valid),
      .in_data    (in_byte),
      .read_enable(read),
      .empty      (fifo_empty),
      .out_valid  (fifo_valid),
      .out_data   (fifo_byte),
      .overflow   (overflow)
  );

  message_framer framer (
      .clk      (clk),
      .in_valid (fifo_valid),
      .in_byte  (fifo_byte),
      .out_valid(framed_valid),
      .out_byte (framed_byte),
      .out_first(framed_first),
      .out_last (framed_last)
  );

  itch_parser #(.LOCATE(LOCATE)) parser (
      .clk            (clk),
      .in_valid       (framed_valid),
      .in_byte        (framed_byte),
      .in_first       (framed_first),
      .in_last        (framed_last),
      .probe_valid    (probe_valid),
      .command_valid  (command_valid),
      .command_op     (command_op),
      .order_reference(order_reference),
      .new_reference  (new_reference),
      .sell           (sell),
      .shares         (shares),
      .price          (price)
  );

  book_engine #(
      .SLOT_BITS  (SLOT_BITS),
      .LADDER_BITS(LADDER_BITS),
      .CAPACITY   (CAPACITY)
  ) engine (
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

  output_encoder encoder (
      .clk            (clk),
      .event_valid    (event_valid),
      .event_ready    (event_ready),
      .event_error    (event_error),
      .error_code     (error_code),
      .error_reference(error_reference),
      .bid_price      (bid_price),
      .bid_size       (bid_size),
      .ask_price      (ask_price),
      .ask_size       (ask_size),
      .byte_valid     (out_valid),
      .byte_data      (out_byte),
      .byte_ready     (out_ready)
  );
endmodule
