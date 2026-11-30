// Wireworld for a display: the current grid and the next grid of a
// WIDTH x HEIGHT torus, and one generation for each frame.  Each cell has
// the 2-bit code of wireworld::Cell.
//
// grid_engine holds the grids.  The display reads the cell at <cell_addr>
// (y * WIDTH + x) of the current grid on <cell_data>, one clock cycle
// later.  At a <start> pulse, rom_loader copies the start grid from a
// read-only memory (<rom_addr>, and <rom_data> one clock cycle later), and
// wireworld_step then computes the next grid.  At a <frame_done> pulse, if
// the next grid is complete, the two grids change roles and wireworld_step
// computes the next generation.  If it is not complete, the display shows
// the same grid again.
module wireworld_engine #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire                  start,
    input  wire                  frame_done,
    output wire [ADDR_WIDTH-1:0] rom_addr,
    input  wire [1:0]            rom_data,
    input  wire [ADDR_WIDTH-1:0] cell_addr,
    output wire [1:0]            cell_data
);
  wire                  load_done;
  wire                  load_we;
  wire [ADDR_WIDTH-1:0] load_addr;
  wire [1:0]            load_data;
  wire                  step_start;
  wire                  step_done;
  wire [ADDR_WIDTH-1:0] step_read_addr;
  wire [1:0]            step_read_data;
  wire                  step_we;
  wire [ADDR_WIDTH-1:0] step_write_addr;
  wire [1:0]            step_write_data;

  rom_loader #(
      .CELLS(WIDTH * HEIGHT),
      .BITS (2)
  ) loader (
      .clk         (clk),
      .start       (start),
      .done        (load_done),
      .rom_addr    (rom_addr),
      .rom_data    (rom_data),
      .write_enable(load_we),
      .write_addr  (load_addr),
      .write_data  (load_data)
  );

  wireworld_step #(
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

  grid_engine #(
      .CELLS(WIDTH * HEIGHT),
      .BITS (2)
  ) grids (
      .clk            (clk),
      .frame_done     (frame_done),
      .run_free       (1'b0),
      .load_done      (load_done),
      .load_we        (load_we),
      .load_addr      (load_addr),
      .load_data      (load_data),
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
