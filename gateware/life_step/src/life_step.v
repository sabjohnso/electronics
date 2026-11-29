// One generation of a game of life on a torus of WIDTH x HEIGHT cells, as
// life::step in libs/life.  BIRTH and SURVIVE give the rule as life::Rule
// does: bit n is set when a count of n live neighbours makes a dead cell
// alive, or keeps a live cell alive.  The default is Conway's game, B3/S23.
//
// moore_step does the scan, with 1-bit cells, and the ports have the same
// meaning as there: a <start> pulse computes the next grid, the memory of
// the current grid gives the cell at <read_addr> one clock cycle later on
// <read_data>, the module writes each cell of the next grid with
// <write_enable>, and <done> follows the last write.  27 cycles and a write
// for each cell.
module life_step #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter [8:0] BIRTH = 9'b000001000,
    parameter [8:0] SURVIVE = 9'b000001100,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire                  start,
    output wire                  done,
    output wire [ADDR_WIDTH-1:0] read_addr,
    input  wire                  read_data,
    output wire                  write_enable,
    output wire [ADDR_WIDTH-1:0] write_addr,
    output wire                  write_data
);
  wire       alive;
  wire [3:0] count;
  wire       next = alive ? SURVIVE[count] : BIRTH[count];

  moore_step #(
      .WIDTH (WIDTH),
      .HEIGHT(HEIGHT),
      .BITS  (1)
  ) scan (
      .clk         (clk),
      .start       (start),
      .done        (done),
      .read_addr   (read_addr),
      .read_data   (read_data),
      .centre      (alive),
      .count       (count),
      .next        (next),
      .write_enable(write_enable),
      .write_addr  (write_addr),
      .write_data  (write_data)
  );
endmodule
