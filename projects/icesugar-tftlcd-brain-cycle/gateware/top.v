// Brian's Brain on the POM-TFTLCD display, fast until its state is
// periodic: a torus of 60 x 80 cells, each a block of 4 x 4 pixels, black
// when off, white when on and blue when dying.
//
// A pseudo-random pattern of on cells starts the game at power-on, from the
// same seed as icesugar-tftlcd-brain.  brain_cycle_engine computes the
// generations as fast as brain_step can, and the display shows the current
// grid in each frame.  When the state is periodic, the display shows the
// cycle, one generation in each frame.  Push S2 to start again with a new
// pattern.  Connect the display connector of the module (J2) to PMOD2 of
// the iCESugar, as for icesugar-tftlcd.
module top (
    input  wire clk,       // 12 MHz
    output wire pmod2_12,  // CS (J2 pin 1), low selects the display
    output wire pmod2_11,  // MOSI (J2 pin 2)
    output wire pmod2_9,   // SCK (J2 pin 4), 6 MHz
    output wire pmod2_3    // D/C (J2 pin 10), high for data
);
  localparam integer CELL = 4;
  localparam integer COLUMNS = 240 / CELL;
  localparam integer ROWS = 320 / CELL;
  localparam integer ADDR_WIDTH = $clog2(COLUMNS * ROWS);

  wire                  slow_clock;
  wire [15:0]           seed;
  wire                  seed_valid;
  wire [8:0]            x;
  wire [8:0]            y;
  wire [ADDR_WIDTH-1:0] cell_addr;
  wire [1:0]            cell_data;
  wire [15:0]           colour;
  wire                  frame_done;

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

  brain_cycle_engine #(
      .WIDTH (COLUMNS),
      .HEIGHT(ROWS)
  ) engine (
      .clk       (clk),
      .seed      (seed),
      .seed_valid(seed_valid),
      .frame_done(frame_done),
      .cell_addr (cell_addr),
      .cell_data (cell_data),
      .periodic  (),
      .period    ()
  );

  brain_view #(
      .CELL   (CELL),
      .COLUMNS(COLUMNS),
      .ROWS   (ROWS)
  ) view (
      .x        (x),
      .y        (y),
      .cell_addr(cell_addr),
      .cell_data(cell_data),
      .colour   (colour)
  );

  ili9341_display #(.REPEAT(1)) screen (
      .clk       (clk),
      .x         (x),
      .y         (y),
      .colour    (colour),
      .frame_done(frame_done),
      .cs_n      (pmod2_12),
      .sck       (pmod2_9),
      .mosi      (pmod2_11),
      .dc        (pmod2_3)
  );
endmodule
