// Sets a colour from text commands, one character for each clock cycle
// with <valid> high:
//
//   k r g b y c m w   off, red, green, blue, yellow, cyan, magenta, white
//   #rrggbb           red, green and blue brightness in hex (0-9, a-f, A-F)
//
// A character that is not a hex digit cancels an unfinished #rrggbb, and
// then counts as a command of its own.  Other characters change nothing.
// The colour starts as off.
module colour_command (
    input  wire       clk,
    input  wire [7:0] data,
    input  wire       valid,
    output reg  [7:0] red = 8'd0,
    output reg  [7:0] green = 8'd0,
    output reg  [7:0] blue = 8'd0
);
  reg        in_hex = 1'b0;
  reg [2:0]  digits = 3'd0;
  reg [19:0] partial = 20'd0;

  wire is_digit = data >= "0" && data <= "9";
  wire is_lower = data >= "a" && data <= "f";
  wire is_upper = data >= "A" && data <= "F";
  wire is_hex   = is_digit || is_lower || is_upper;

  wire [7:0] nibble_code = is_digit ? data - "0"
                         : is_lower ? data - "a" + 8'd10
                         : data - "A" + 8'd10;
  wire [3:0] nibble = nibble_code[3:0];

  always @(posedge clk) begin
    if (valid) begin
      if (in_hex && is_hex) begin
        add_digit();
      end else begin
        in_hex <= 1'b0;
        run_letter();
      end
    end
  end

  task add_digit;
    if (digits == 3'd5) begin
      {red, green, blue} <= {partial, nibble};
      in_hex <= 1'b0;
    end else begin
      partial <= {partial[15:0], nibble};
      digits  <= digits + 3'd1;
    end
  endtask

  task run_letter;
    case (data)
      "#": begin
        in_hex <= 1'b1;
        digits <= 3'd0;
      end
      "k": {red, green, blue} <= 24'h000000;
      "r": {red, green, blue} <= 24'hff0000;
      "g": {red, green, blue} <= 24'h00ff00;
      "b": {red, green, blue} <= 24'h0000ff;
      "y": {red, green, blue} <= 24'hffff00;
      "c": {red, green, blue} <= 24'h00ffff;
      "m": {red, green, blue} <= 24'hff00ff;
      "w": {red, green, blue} <= 24'hffffff;
      default: ;
    endcase
  endtask
endmodule
