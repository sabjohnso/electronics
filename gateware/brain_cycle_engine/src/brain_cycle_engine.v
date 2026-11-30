// Brian's Brain that runs as fast as brain_step can until its state is
// periodic, and then shows one generation in each frame.
//
// brain_engine computes the generations from the seed with <run_free>
// high: the grids change roles as soon as each generation is complete.
// cycle_detector watches the generations.  When a generation repeats the
// saved one, <periodic> goes high, and <period> is the period of the
// cycle.  Then <run_free> goes low, and the display shows the cycle, one
// generation in each frame, again and again.  The display reads the cell
// at <cell_addr> on <cell_data>, as for brain_engine.
module brain_cycle_engine #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire [15:0]           seed,
    input  wire                  seed_valid,
    input  wire                  frame_done,
    input  wire [ADDR_WIDTH-1:0] cell_addr,
    output wire [1:0]            cell_data,
    output wire                  periodic,
    output wire [31:0]           period
);
  wire                  generation_we;
  wire [ADDR_WIDTH-1:0] generation_addr;
  wire [1:0]            generation_data;
  wire                  generation_done;

  brain_engine #(
      .WIDTH (WIDTH),
      .HEIGHT(HEIGHT)
  ) engine (
      .clk            (clk),
      .seed           (seed),
      .seed_valid     (seed_valid),
      .frame_done     (frame_done),
      .run_free       (!periodic),
      .cell_addr      (cell_addr),
      .cell_data      (cell_data),
      .generation_we  (generation_we),
      .generation_addr(generation_addr),
      .generation_data(generation_data),
      .generation_done(generation_done)
  );

  cycle_detector #(
      .CELLS(WIDTH * HEIGHT),
      .BITS (2)
  ) detector (
      .clk            (clk),
      .cell_we        (generation_we),
      .cell_addr      (generation_addr),
      .cell_data      (generation_data),
      .generation_done(generation_done),
      .periodic       (periodic),
      .period         (period)
  );
endmodule
