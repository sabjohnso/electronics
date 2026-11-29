// The game of life for a display: the current grid and the next grid of a
// WIDTH x HEIGHT torus, the seed, and one generation for each frame.  BIRTH
// and SURVIVE give the rule, as for life_step; the default is Conway's
// game, B3/S23.
//
// The display reads the cell at <cell_addr> (y * WIDTH + x) of the current
// grid on <cell_alive>, one clock cycle later.  life_step reads the current
// grid at the same time, and a memory block has only one read port, so each
// grid has two copies: one for the display and one for life_step.  Each
// write goes to both copies.
//
// At a <seed_valid> pulse, life_seed fills the current grid from <seed>,
// and life_step then computes the next grid.  Until then, the grids are
// empty.  At a <frame_done> pulse, if the next grid is
// complete, the two grids change roles and life_step computes the next
// generation.  If it is not complete, the display shows the same grid
// again.  Thus a frame never shows two generations.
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
  localparam integer CELLS = WIDTH * HEIGHT;

  localparam [1:0] SEEDING = 2'd0, STEPPING = 2'd1, READY = 2'd2;

  reg [1:0] state = SEEDING;
  reg       current = 1'b0;  // the grid pair that is current
  reg       step_start = 1'b0;

  wire                  seed_done;
  wire                  seed_we;
  wire [ADDR_WIDTH-1:0] seed_addr;
  wire                  seed_data;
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

  always @(posedge clk) begin
    step_start <= 1'b0;
    case (state)
      SEEDING: begin
        if (seed_done) begin
          step_start <= 1'b1;
          state      <= STEPPING;
        end
      end
      STEPPING: if (step_done) state <= READY;
      default: begin  // READY
        if (frame_done) begin
          current    <= !current;
          step_start <= 1'b1;
          state      <= STEPPING;
        end
      end
    endcase
  end

  // The writes: the seed writes the current pair, life_step the other one.
  wire                  write_current = state == SEEDING && seed_we;
  wire                  write_other = step_we;
  wire [ADDR_WIDTH-1:0] write_addr = state == SEEDING ? seed_addr
                                                      : step_write_addr;
  wire                  write_data = state == SEEDING ? seed_data
                                                      : step_write_data;
  wire                  write_pair_0 = current ? write_other : write_current;
  wire                  write_pair_1 = current ? write_current : write_other;

  // The four grids: pair 0 and pair 1, each with a copy for the display and
  // a copy for life_step.
  reg display_0 [0:CELLS-1];
  reg display_1 [0:CELLS-1];
  reg step_0 [0:CELLS-1];
  reg step_1 [0:CELLS-1];
  reg display_0_data = 1'b0;
  reg display_1_data = 1'b0;
  reg step_0_data = 1'b0;
  reg step_1_data = 1'b0;
  reg read_current = 1'b0;  // <current> at the read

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

  assign cell_alive     = read_current ? display_1_data : display_0_data;
  assign step_read_data = read_current ? step_1_data : step_0_data;
endmodule
