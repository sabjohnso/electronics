// The pixel source of Brian's Brain for ili9341: each cell of a grid of
// COLUMNS x ROWS cells is a block of CELL x CELL pixels.  The colours are
// black for an off cell, white for an on cell and blue for a dying cell.
//
// <cell_addr> is the address of the cell of the pixel (<x>, <y>), row by
// row: (y / CELL) * COLUMNS + x / CELL.  The grid memory gives the 2-bit
// code of the cell (brians_brain::Cell) on <cell_data> one clock cycle
// later, so <colour> follows <x> and <y> one cycle late, as in life_view.
module brain_view #(
    parameter integer CELL = 4,
    parameter integer COLUMNS = 60,
    parameter integer ROWS = 80,
    parameter integer ADDR_WIDTH = $clog2(COLUMNS * ROWS)
) (
    input  wire [8:0]            x,
    input  wire [8:0]            y,
    output wire [ADDR_WIDTH-1:0] cell_addr,
    input  wire [1:0]            cell_data,
    output reg  [15:0]           colour
);
  // RGB 5-6-5 colours.
  localparam [15:0] BLACK = 16'h0000;
  localparam [15:0] WHITE = 16'hffff;
  localparam [15:0] BLUE = 16'h001f;

  localparam [8:0] CELL_PIXELS = CELL[8:0];

  wire [8:0] column = x / CELL_PIXELS;
  wire [8:0] row = y / CELL_PIXELS;

  wire [31:0] address = row * COLUMNS + {23'd0, column};

  assign cell_addr = address[ADDR_WIDTH-1:0];

  always @(*) begin
    case (cell_data)
      2'd1:    colour = WHITE;  // on
      2'd2:    colour = BLUE;   // dying
      default: colour = BLACK;  // off
    endcase
  end
endmodule
