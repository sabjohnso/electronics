// The grids of a cellular automaton for a display: the current grid and the
// next grid of CELLS cells of BITS bits each, and one generation for each
// frame.  The loader and the stepper are outside: life_engine and
// wireworld_engine connect them.
//
// The display reads the cell at <cell_addr> of the current grid on
// <cell_data>, one clock cycle later.  The stepper reads the current grid
// at the same time, and a memory block has only one read port, so each grid
// has two copies: one for the display and one for the stepper.  Each write
// goes to both copies.
//
// First the loader writes the current grid (<load_we>, <load_addr>,
// <load_data>).  At <load_done>, the module starts the stepper
// (<step_start>), which reads the current grid at <step_read_addr> and gets
// the cell one clock cycle later on <step_read_data>.  The stepper writes
// the next grid (<step_we>, <step_write_addr>, <step_write_data>) and
// pulses <step_done>.  At a <frame_done> pulse, if the next grid is
// complete, the two grids change roles and the stepper computes the next
// generation.  If it is not complete, the display shows the same grid
// again.  Thus a frame never shows two generations.
//
// While <run_free> is high, the grids change roles as soon as the next grid
// is complete, without <frame_done>: the generations follow as fast as the
// stepper computes them, and a frame can show parts of two generations.
module grid_engine #(
    parameter integer CELLS = 4800,
    parameter integer BITS = 1,
    parameter integer ADDR_WIDTH = $clog2(CELLS)
) (
    input  wire                  clk,
    input  wire                  frame_done,
    input  wire                  run_free,
    input  wire                  load_done,
    input  wire                  load_we,
    input  wire [ADDR_WIDTH-1:0] load_addr,
    input  wire [BITS-1:0]       load_data,
    output reg                   step_start = 1'b0,
    input  wire                  step_done,
    input  wire [ADDR_WIDTH-1:0] step_read_addr,
    output wire [BITS-1:0]       step_read_data,
    input  wire                  step_we,
    input  wire [ADDR_WIDTH-1:0] step_write_addr,
    input  wire [BITS-1:0]       step_write_data,
    input  wire [ADDR_WIDTH-1:0] cell_addr,
    output wire [BITS-1:0]       cell_data
);
  localparam [1:0] LOADING = 2'd0, STEPPING = 2'd1, READY = 2'd2;

  reg [1:0] state = LOADING;
  reg       current = 1'b0;  // the grid pair that is current

  always @(posedge clk) begin
    step_start <= 1'b0;
    case (state)
      LOADING: begin
        if (load_done) begin
          step_start <= 1'b1;
          state      <= STEPPING;
        end
      end
      STEPPING: if (step_done) state <= READY;
      default: begin  // READY
        if (frame_done || run_free) begin
          current    <= !current;
          step_start <= 1'b1;
          state      <= STEPPING;
        end
      end
    endcase
  end

  // The writes: the loader writes the current pair, the stepper the other
  // one.
  wire                  write_current = state == LOADING && load_we;
  wire                  write_other = step_we;
  wire [ADDR_WIDTH-1:0] write_addr = state == LOADING ? load_addr
                                                      : step_write_addr;
  wire [BITS-1:0]       write_data = state == LOADING ? load_data
                                                      : step_write_data;
  wire                  write_pair_0 = current ? write_other : write_current;
  wire                  write_pair_1 = current ? write_current : write_other;

  // The four grids: pair 0 and pair 1, each with a copy for the display and
  // a copy for the stepper.
  reg [BITS-1:0] display_0 [0:CELLS-1];
  reg [BITS-1:0] display_1 [0:CELLS-1];
  reg [BITS-1:0] step_0 [0:CELLS-1];
  reg [BITS-1:0] step_1 [0:CELLS-1];
  reg [BITS-1:0] display_0_data = {BITS{1'b0}};
  reg [BITS-1:0] display_1_data = {BITS{1'b0}};
  reg [BITS-1:0] step_0_data = {BITS{1'b0}};
  reg [BITS-1:0] step_1_data = {BITS{1'b0}};
  reg            read_current = 1'b0;  // <current> at the read

  always @(posedge clk) begin
    if (write_pair_0) display_0[write_addr] <= write_data;
    display_0_data <= display_0[cell_addr];
  end

  always @(posedge clk) begin
    if (write_pair_1) display_1[write_addr] <= write_data;
    display_1_data <= display_1[cell_addr];
  end

  always @(posedge clk) begin
    if (write_pair_0) step_0[write_addr] <= write_data;
    step_0_data <= step_0[step_read_addr];
  end

  always @(posedge clk) begin
    if (write_pair_1) step_1[write_addr] <= write_data;
    step_1_data <= step_1[step_read_addr];
  end

  always @(posedge clk) read_current <= current;

  assign cell_data      = read_current ? display_1_data : display_0_data;
  assign step_read_data = read_current ? step_1_data : step_0_data;
endmodule
