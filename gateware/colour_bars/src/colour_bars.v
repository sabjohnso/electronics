// A test pattern: eight vertical bars of equal width across a display of
// WIDTH pixels (a multiple of 8), from the left: white, yellow, cyan,
// green, magenta, red, blue and black.  <colour> is the RGB 5-6-5 colour of
// the pixels in column <x>.
module colour_bars #(
    parameter integer WIDTH = 240
) (
    input  wire [8:0]  x,
    output reg  [15:0] colour
);
  localparam integer BAR_WIDTH = WIDTH / 8;

  wire [8:0] bar = x / BAR_WIDTH[8:0];

  always @* begin
    case (bar)
      9'd0:    colour = 16'hffff;  // white
      9'd1:    colour = 16'hffe0;  // yellow
      9'd2:    colour = 16'h07ff;  // cyan
      9'd3:    colour = 16'h07e0;  // green
      9'd4:    colour = 16'hf81f;  // magenta
      9'd5:    colour = 16'hf800;  // red
      9'd6:    colour = 16'h001f;  // blue
      default: colour = 16'h0000;  // black
    endcase
  end
endmodule
