// The display path of a game of life on a display of 16 x 12 pixels: a grid
// memory of 4 x 3 cells, which the test loads through <load_we>, life_view
// with cells of 4 x 4 pixels, ili9341 and display_spi.  The grid memory
// gives a cell one clock cycle after its address, as an EBR block does.
// test_life_view.cpp uses the same sizes.
module life_view_tb (
    input  wire       clk,
    input  wire       load_we,
    input  wire [3:0] load_addr,
    input  wire       load_data,
    output wire       frame_done,
    output wire       cs_n,
    output wire       sck,
    output wire       mosi,
    output wire       dc
);
  reg         grid [0:11];
  reg         cell_alive;
  wire [3:0]  cell_addr;
  wire [8:0]  x;
  wire [8:0]  y;
  wire [15:0] colour;
  wire        valid;
  wire        dc_out;
  wire [7:0]  data;
  wire        ready;

  always @(posedge clk) begin
    if (load_we) grid[load_addr] <= load_data;
    cell_alive <= grid[cell_addr];
  end

  life_view #(
      .CELL   (4),
      .COLUMNS(4),
      .ROWS   (3)
  ) view (
      .x        (x),
      .y        (y),
      .cell_addr(cell_addr),
      .cell_alive(cell_alive),
      .colour   (colour)
  );

  ili9341 #(
      .WIDTH      (16),
      .HEIGHT     (12),
      .WAIT_CYCLES(4)
  ) display (
      .clk       (clk),
      .valid     (valid),
      .dc        (dc_out),
      .data      (data),
      .ready     (ready),
      .x         (x),
      .y         (y),
      .colour    (colour),
      .frame_done(frame_done)
  );

  display_spi bus (
      .clk  (clk),
      .valid(valid),
      .dc_in(dc_out),
      .data (data),
      .ready(ready),
      .cs_n (cs_n),
      .sck  (sck),
      .mosi (mosi),
      .dc   (dc)
  );
endmodule
