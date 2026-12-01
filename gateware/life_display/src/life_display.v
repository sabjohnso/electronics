// A game of life of the B/S family on the POM-TFTLCD display (240 x 320
// pixels, ILI9341): a torus of (240 / CELL) x (320 / CELL) cells, each a
// block of CELL x CELL pixels, white when alive and dark blue when dead.
// BIRTH and SURVIVE give the rule, as for life_step.  The display shows one
// generation in each frame.
//
// A pseudo-random pattern starts the game at power-on and after each
// reset of the FPGA.  Its seed mixes the counts of <clk> cycles in 64
// periods of the internal 10 kHz oscillator (SB_LFOSC), which change from
// one start to the next.  <cs_n>, <sck>, <mosi> and <dc> go to the display.
//
// This module has no host test: SB_LFOSC has no simulation model, and the
// modules that it connects have their tests.
module life_display #(
    parameter integer CELL = 2,
    parameter [8:0] BIRTH = 9'b000001000,
    parameter [8:0] SURVIVE = 9'b000001100
) (
    input  wire clk,   // 12 MHz
    output wire cs_n,
    output wire sck,   // 6 MHz
    output wire mosi,
    output wire dc
);
  localparam integer COLUMNS = 240 / CELL;
  localparam integer ROWS = 320 / CELL;
  localparam integer ADDR_WIDTH = $clog2(COLUMNS * ROWS);

  wire [8:0]            x;
  wire [8:0]            y;
  wire [ADDR_WIDTH-1:0] cell_addr;
  wire                  cell_alive;
  wire [15:0]           colour;
  wire                  frame_done;
  wire                  slow_clock;
  wire [15:0]           seed;
  wire                  seed_valid;

  // The internal low-frequency oscillator, about 10 kHz.
  SB_LFOSC oscillator (
      .CLKLFPU(1'b1),
      .CLKLFEN(1'b1),
      .CLKLF  (slow_clock)
  );

  oscillator_seed #(.PERIODS(64)) seeder (
      .clk  (clk),
      .slow (slow_clock),
      .seed (seed),
      .valid(seed_valid)
  );

  life_engine #(
      .WIDTH  (COLUMNS),
      .HEIGHT (ROWS),
      .BIRTH  (BIRTH),
      .SURVIVE(SURVIVE)
  ) engine (
      .clk       (clk),
      .seed      (seed),
      .seed_valid(seed_valid),
      .frame_done(frame_done),
      .cell_addr (cell_addr),
      .cell_alive(cell_alive)
  );

  life_view #(
      .CELL   (CELL),
      .COLUMNS(COLUMNS),
      .ROWS   (ROWS)
  ) view (
      .x         (x),
      .y         (y),
      .cell_addr (cell_addr),
      .cell_alive(cell_alive),
      .colour    (colour)
  );

  ili9341_display #(.REPEAT(1)) screen (
      .clk       (clk),
      .x         (x),
      .y         (y),
      .colour    (colour),
      .frame_done(frame_done),
      .cs_n      (cs_n),
      .sck       (sck),
      .mosi      (mosi),
      .dc        (dc)
  );
endmodule
