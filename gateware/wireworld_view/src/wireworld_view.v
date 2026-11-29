// The pixel source of Wireworld for ili9341: each cell of a grid of
// COLUMNS x ROWS cells is a block of CELL x CELL pixels.  The colours are
// black for an empty cell, blue for an electron head, red for an electron
// tail and yellow for a conductor.
//
// <cell_addr> is the address of the cell of the pixel (<x>, <y>), row by
// row: (y / CELL) * COLUMNS + x / CELL.  The grid memory gives the 2-bit
// code of the cell (wireworld::Cell) on <cell_data> one clock cycle later,
// so <colour> follows <x> and <y> one cycle late, as in life_view.
module wireworld_view #(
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
  localparam [15:0] BLUE = 16'h001f;
  localparam [15:0] RED = 16'hf800;
  localparam [15:0] YELLOW = 16'hffe0;

  localparam [8:0] CELL_PIXELS = CELL[8:0];

  wire [8:0] column = x / CELL_PIXELS;
  wire [8:0] row = y / CELL_PIXELS;

  wire [31:0] address = row * COLUMNS + {23'd0, column};

  assign cell_addr = address[ADDR_WIDTH-1:0];

  always @(*) begin
    case (cell_data)
      2'd1:    colour = BLUE;    // electron head
      2'd2:    colour = RED;     // electron tail
      2'd3:    colour = YELLOW;  // conductor
      default: colour = BLACK;   // empty
    endcase
  end
endmodule
