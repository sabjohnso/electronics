// Brian's Brain for a display: the current grid and the next grid of a
// WIDTH x HEIGHT torus, the seed, and one generation for each frame.  Each
// cell has the 2-bit code of brians_brain::Cell.
//
// grid_engine holds the grids.  The display reads the cell at <cell_addr>
// (y * WIDTH + x) of the current grid on <cell_data>, one clock cycle
// later.  At a <seed_valid> pulse, life_seed fills the current grid from
// <seed>: each live cell of its pattern is an on cell, and each other cell
// is off.  brain_step then computes the next grid.  At a <frame_done>
// pulse, if the next grid is complete, the two grids change roles and
// brain_step computes the next generation.  If it is not complete, the
// display shows the same grid again.
module brain_engine #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire [15:0]           seed,
    input  wire                  seed_valid,
    input  wire                  frame_done,
    input  wire [ADDR_WIDTH-1:0] cell_addr,
    output wire [1:0]            cell_data
);
  wire                  seed_done;
  wire                  seed_we;
  wire [ADDR_WIDTH-1:0] seed_addr;
  wire                  seed_alive;
  wire                  step_start;
  wire                  step_done;
  wire [ADDR_WIDTH-1:0] step_read_addr;
  wire [1:0]            step_read_data;
  wire                  step_we;
  wire [ADDR_WIDTH-1:0] step_write_addr;
  wire [1:0]            step_write_data;

  life_seed #(
      .WIDTH (WIDTH),
      .HEIGHT(HEIGHT)
  ) seeder (
      .clk         (clk),
      .seed        (seed),
      .start       (seed_valid),
      .done        (seed_done),
      .write_enable(seed_we),
      .write_addr  (seed_addr),
      .write_data  (seed_alive)
  );

  brain_step #(
      .WIDTH (WIDTH),
      .HEIGHT(HEIGHT)
  ) stepper (
      .clk         (clk),
      .start       (step_start),
      .done        (step_done),
      .read_addr   (step_read_addr),
      .read_data   (step_read_data),
      .write_enable(step_we),
      .write_addr  (step_write_addr),
      .write_data  (step_write_data)
  );

  // A live cell of the seed is an on cell (code 1).
  grid_engine #(
      .CELLS(WIDTH * HEIGHT),
      .BITS (2)
  ) grids (
      .clk            (clk),
      .frame_done     (frame_done),
      .load_done      (seed_done),
      .load_we        (seed_we),
      .load_addr      (seed_addr),
      .load_data      ({1'b0, seed_alive}),
      .step_start     (step_start),
      .step_done      (step_done),
      .step_read_addr (step_read_addr),
      .step_read_data (step_read_data),
      .step_we        (step_we),
      .step_write_addr(step_write_addr),
      .step_write_data(step_write_data),
      .cell_addr      (cell_addr),
      .cell_data      (cell_data)
  );
endmodule
