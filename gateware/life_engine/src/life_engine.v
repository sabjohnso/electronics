// The game of life for a display: the current grid and the next grid of a
// WIDTH x HEIGHT torus, the seed, and one generation for each frame.  BIRTH
// and SURVIVE give the rule, as for life_step; the default is Conway's
// game, B3/S23.
//
// grid_engine holds the grids.  The display reads the cell at <cell_addr>
// (y * WIDTH + x) of the current grid on <cell_alive>, one clock cycle
// later.  At a <seed_valid> pulse, life_seed fills the current grid from
// <seed>, and life_step then computes the next grid.  Until then, the grids
// are empty.  At a <frame_done> pulse, if the next grid is complete, the two
// grids change roles and life_step computes the next generation.  If it is
// not complete, the display shows the same grid again.  Thus a frame never
// shows two generations.
module life_engine #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter [8:0] BIRTH = 9'b000001000,
    parameter [8:0] SURVIVE = 9'b000001100,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire [15:0]           seed,
    input  wire                  seed_valid,
    input  wire                  frame_done,
    input  wire [ADDR_WIDTH-1:0] cell_addr,
    output wire                  cell_alive
);
  wire                  seed_done;
  wire                  seed_we;
  wire [ADDR_WIDTH-1:0] seed_addr;
  wire                  seed_data;
  wire                  step_start;
  wire                  step_done;
  wire [ADDR_WIDTH-1:0] step_read_addr;
  wire                  step_read_data;
  wire                  step_we;
  wire [ADDR_WIDTH-1:0] step_write_addr;
  wire                  step_write_data;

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
      .write_data  (seed_data)
  );

  life_step #(
      .WIDTH  (WIDTH),
      .HEIGHT (HEIGHT),
      .BIRTH  (BIRTH),
      .SURVIVE(SURVIVE)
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

  grid_engine #(
      .CELLS(WIDTH * HEIGHT),
      .BITS (1)
  ) grids (
      .clk            (clk),
      .frame_done     (frame_done),
      .run_free       (1'b0),
      .load_done      (seed_done),
      .load_we        (seed_we),
      .load_addr      (seed_addr),
      .load_data      (seed_data),
      .step_start     (step_start),
      .step_done      (step_done),
      .step_read_addr (step_read_addr),
      .step_read_data (step_read_data),
      .step_we        (step_we),
      .step_write_addr(step_write_addr),
      .step_write_data(step_write_data),
      .cell_addr      (cell_addr),
      .cell_data      (cell_alive)
  );
endmodule
