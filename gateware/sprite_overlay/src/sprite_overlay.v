// A square sprite of SIZE x SIZE pixels in the colour COLOUR, over a
// background.  The top-left pixel of the square is (<sprite_x>,
// <sprite_y>).  For the pixel (<x>, <y>), <colour> is COLOUR inside the
// square, and <background> outside it.
module sprite_overlay #(
    parameter integer SIZE   = 32,
    parameter [15:0]  COLOUR = 16'hffff
) (
    input  wire [8:0]  x,
    input  wire [8:0]  y,
    input  wire [8:0]  sprite_x,
    input  wire [8:0]  sprite_y,
    input  wire [15:0] background,
    output wire [15:0] colour
);
  localparam [9:0] WIDE_SIZE = SIZE[9:0];

  wire inside_x = x >= sprite_x && {1'b0, x} < {1'b0, sprite_x} + WIDE_SIZE;
  wire inside_y = y >= sprite_y && {1'b0, y} < {1'b0, sprite_y} + WIDE_SIZE;

  assign colour = inside_x && inside_y ? COLOUR : background;
endmodule
