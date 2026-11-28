// sprite_overlay with a square of 4 x 4 pixels in the colour 16'h1234.
// test_sprite_overlay.cpp uses the same values.
module sprite_overlay_tb (
    input  wire [8:0]  x,
    input  wire [8:0]  y,
    input  wire [8:0]  sprite_x,
    input  wire [8:0]  sprite_y,
    input  wire [15:0] background,
    output wire [15:0] colour
);
  sprite_overlay #(
      .SIZE(4),
      .COLOUR(16'h1234)
  ) dut (
      .x(x),
      .y(y),
      .sprite_x(sprite_x),
      .sprite_y(sprite_y),
      .background(background),
      .colour(colour)
  );
endmodule
