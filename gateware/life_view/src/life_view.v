// The pixel source of a game of life for ili9341: each cell of a grid of
// COLUMNS x ROWS cells is a block of CELL x CELL pixels, white if the cell
// is alive and dark blue if it is dead.
//
// <cell_addr> is the address of the cell of the pixel (<x>, <y>), row by
// row: (y / CELL) * COLUMNS + x / CELL.  The grid memory gives the cell on
// <cell_alive> one clock cycle later, so <colour> follows <x> and <y> one
// cycle late.  ili9341 sends a pixel in 32 cycles through display_spi, so
// the late colour is in time; test_life_view.cpp checks the whole path.
module life_view #(
    parameter integer CELL = 4,
    parameter integer COLUMNS = 60,
    parameter integer ROWS = 80,
    parameter integer ADDR_WIDTH = $clog2(COLUMNS * ROWS)
) (
    input  wire [8:0]            x,
    input  wire [8:0]            y,
    output wire [ADDR_WIDTH-1:0] cell_addr,
    input  wire                  cell_alive,
    output wire [15:0]           colour
);
  localparam [15:0] LIVE = 16'hffff;  // white
  localparam [15:0] DEAD = 16'h0010;  // dark blue (RGB 5-6-5)

  localparam [8:0] CELL_PIXELS = CELL[8:0];

  wire [8:0] column = x / CELL_PIXELS;
  wire [8:0] row = y / CELL_PIXELS;

  wire [31:0] address = row * COLUMNS + {23'd0, column};

  assign cell_addr = address[ADDR_WIDTH-1:0];
  assign colour    = cell_alive ? LIVE : DEAD;
endmodule
