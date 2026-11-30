// Brent's cycle search on the generations of a grid of CELLS cells of BITS
// bits, as torus::find_cycle in libs/torus.  The module watches the writes
// of the loader and of the stepper: <cell_we>, <cell_addr> and <cell_data>
// for each cell, then a <generation_done> pulse after the last cell.  The
// first generation after power-on is x(0), the start grid.
//
// The module keeps one saved grid: x(0) first, then x(1), x(3), x(7), ...
// It compares each cell of each new generation with the saved cell at the
// same address.  When a whole generation is equal to the saved grid,
// <periodic> goes high and stays high, and <period> is the number of
// generations since the save: the period of the cycle.  When the module
// saves a generation, it writes each cell into the saved grid after the
// comparison, so the search needs no time of its own.
//
// The counters have COUNT_WIDTH bits.  The default of 32 bits is enough
// for searches of up to 2^31 generations.
//
// The module reads the saved cell in the clock cycle of the write and
// compares it in the next cycle, so the writes can come in consecutive
// cycles.  <generation_done> can come in the cycle after the last write.
module cycle_detector #(
    parameter integer CELLS = 4800,
    parameter integer BITS = 2,
    parameter integer COUNT_WIDTH = 32,
    parameter integer ADDR_WIDTH = $clog2(CELLS)
) (
    input  wire                   clk,
    input  wire                   cell_we,
    input  wire [ADDR_WIDTH-1:0]  cell_addr,
    input  wire [BITS-1:0]        cell_data,
    input  wire                   generation_done,
    output reg                    periodic = 1'b0,
    output reg  [COUNT_WIDTH-1:0] period = 0
);
  localparam [COUNT_WIDTH-1:0] ONE = 1;

  reg [BITS-1:0] saved [0:CELLS-1];

  // Brent's counters: the generations since the save (<since_save>, for
  // the generation that comes now) and the power of 2 for the next save.
  reg                   first = 1'b1;     // the generation is x(0)
  reg                   save_now = 1'b1;  // save the generation that comes
  reg [COUNT_WIDTH-1:0] power = ONE;
  reg [COUNT_WIDTH-1:0] since_save = ONE;
  reg                   differs = 1'b0;   // a cell differs from the saved

  // The pipeline: the read of the saved cell, then the comparison.
  reg                  compare = 1'b0;
  reg [ADDR_WIDTH-1:0] compare_addr = 0;
  reg [BITS-1:0]       compare_data = {BITS{1'b0}};
  reg [BITS-1:0]       saved_data = {BITS{1'b0}};
  reg                  done_delayed = 1'b0;

  always @(posedge clk) begin
    compare      <= cell_we;
    compare_addr <= cell_addr;
    compare_data <= cell_data;
    saved_data   <= saved[cell_addr];
    if (compare && save_now && !periodic) saved[compare_addr] <= compare_data;
  end

  always @(posedge clk) begin
    done_delayed <= generation_done;
    if (compare && saved_data != compare_data) differs <= 1'b1;
    if (done_delayed && !periodic) end_of_generation();
  end

  task end_of_generation;
    begin
      differs <= 1'b0;
      if (first) begin
        first <= 1'b0;
      end else if (!differs) begin
        periodic <= 1'b1;
        period   <= since_save;
      end else if (save_now) begin
        power      <= power << 1;
        since_save <= ONE;
        save_now   <= ONE == power << 1;
      end else begin
        since_save <= since_save + ONE;
        save_now   <= since_save + ONE == power;
      end
    end
  endtask
endmodule
