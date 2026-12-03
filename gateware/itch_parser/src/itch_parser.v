// The commands of the order book from the ITCH messages of libs/itch, one
// byte at a time from message_framer.  For each message of the subset with
// the stock locate LOCATE and the right length, <command_valid> is high for
// one clock cycle, two cycles after the last byte:
//
//   op  message               fields
//   0   Add Order (A, F)      order_reference, sell, shares, price
//   1   Executed (E, C),      order_reference, shares
//       Cancel (X)
//   2   Delete (D)            order_reference
//   3   Replace (U)           order_reference (the original),
//                             new_reference,
//                             shares, price
//   4   System Event (S),     none
//       start of messages
//
// <probe_valid> is high for one clock cycle after byte 18 of an order
// message (all but S) with the stock locate LOCATE: <order_reference> then
// holds the reference of the message (the original order of a replace),
// before its command.  The engine can start its probe then; the message
// can still turn out wrong and give no command.
//
// The other fields hold old values.  A System Event is for all the stock
// locates; its other codes give no command.  A message of another type,
// another length or another stock locate, and an Add Order with a side that
// is not 'B' or 'S', give no command.
module itch_parser #(
    parameter [15:0] LOCATE = 16'd1
) (
    input  wire        clk,
    input  wire        in_valid,
    input  wire [7:0]  in_byte,
    input  wire        in_first,
    input  wire        in_last,
    output reg         probe_valid = 1'b0,
    output reg         command_valid = 1'b0,
    output reg  [2:0]  command_op = 3'd0,
    output reg  [63:0] order_reference = 64'd0,
    output reg  [63:0] new_reference = 64'd0,
    output reg         sell = 1'b0,
    output reg  [31:0] shares = 32'd0,
    output reg  [31:0] price = 32'd0
);
  localparam [2:0] ADD = 3'd0, REDUCE = 3'd1, DELETE = 3'd2, REPLACE = 3'd3,
                   RESET = 3'd4;

  reg [7:0]  kind = 8'd0;      // the type byte
  reg [5:0]  count = 6'd0;     // the bytes of the message so far, up to 63
  reg [15:0] locate = 16'd0;
  reg [7:0]  side = 8'd0;
  reg [7:0]  code = 8'd0;      // the event code of a System Event
  reg        complete = 1'b0;  // the last byte came in the cycle before

  // The offset of this byte in its message.
  wire [5:0] index = in_first ? 6'd0 : count;

  wire is_add = kind == "A" || kind == "F";
  wire is_reduce = kind == "E" || kind == "C" || kind == "X";
  wire is_order = is_add || is_reduce || kind == "D" || kind == "U";

  always @(posedge clk) begin
    command_valid <= 1'b0;
    probe_valid   <= 1'b0;
    complete      <= 1'b0;
    if (in_valid && index == 6'd18 && is_order && locate == LOCATE)
      probe_valid <= 1'b1;
    if (in_valid) begin
      take(index, in_first ? in_byte : kind);
      if (in_first) kind <= in_byte;
      count    <= index == 6'd63 ? index : index + 6'd1;
      complete <= in_last;
    end
    if (complete && accepted()) begin
      command_valid <= 1'b1;
      command_op    <= kind == "S" ? RESET : is_add ? ADD
                     : is_reduce ? REDUCE : kind == "D" ? DELETE : REPLACE;
      sell          <= side == "S";
    end
  end

  // Takes the byte at <offset> into its field, for a message of type <t>.
  task take(input [5:0] offset, input [7:0] t);
    begin
      if (offset == 6'd1 || offset == 6'd2) locate <= {locate[7:0], in_byte};
      if (offset >= 6'd11 && offset <= 6'd18)
        order_reference <= {order_reference[55:0], in_byte};
      if (t == "U" && offset >= 6'd19 && offset <= 6'd26)
        new_reference <= {new_reference[55:0], in_byte};
      if ((t == "A" || t == "F") && offset == 6'd19) side <= in_byte;
      if (t == "S" && offset == 6'd11) code <= in_byte;
      if (is_shares(offset, t)) shares <= {shares[23:0], in_byte};
      if (is_price(offset, t)) price <= {price[23:0], in_byte};
    end
  endtask

  function automatic is_shares(input [5:0] offset, input [7:0] t);
    case (t)
      "A", "F":      is_shares = offset >= 6'd20 && offset <= 6'd23;
      "E", "C", "X": is_shares = offset >= 6'd19 && offset <= 6'd22;
      "U":           is_shares = offset >= 6'd27 && offset <= 6'd30;
      default:       is_shares = 1'b0;
    endcase
  endfunction

  function automatic is_price(input [5:0] offset, input [7:0] t);
    case (t)
      "A", "F": is_price = offset >= 6'd32 && offset <= 6'd35;
      "U":      is_price = offset >= 6'd31 && offset <= 6'd34;
      default:  is_price = 1'b0;
    endcase
  endfunction

  // The message has the length of its type, the stock locate and, for an
  // Add Order, a side.  A System Event is the start of messages.
  function automatic accepted;
    reg right_length;
    begin
      case (kind)
        "S":     right_length = count == 6'd12;
        "A":     right_length = count == 6'd36;
        "F":     right_length = count == 6'd40;
        "E":     right_length = count == 6'd31;
        "C":     right_length = count == 6'd36;
        "X":     right_length = count == 6'd23;
        "D":     right_length = count == 6'd19;
        "U":     right_length = count == 6'd35;
        default: right_length = 1'b0;
      endcase
      if (kind == "S") accepted = right_length && code == "O";
      else accepted = right_length && locate == LOCATE &&
                      (!is_add || side == "B" || side == "S");
    end
  endfunction
endmodule
