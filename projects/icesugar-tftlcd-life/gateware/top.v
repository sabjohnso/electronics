// Conway's game of life on the POM-TFTLCD display: a torus of 60 x 80
// cells, each a block of 4 x 4 pixels, white when alive and dark blue when
// dead.  The display shows one generation in each frame, about 5 each
// second.  A pseudo-random pattern starts the game at power-on.  Connect the
// display connector of the module (J2) to PMOD2 of the iCESugar, as for
// icesugar-tftlcd.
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

  wire [8:0]  x;
  wire [8:0]  y;
  wire [12:0] cell_addr;
  wire        cell_alive;
  wire [15:0] colour;
  wire        frame_done;

  life_engine #(
      .WIDTH (COLUMNS),
      .HEIGHT(ROWS)
  ) engine (
      .clk       (clk),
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

  // The display bus.
  wire       valid;
  wire       dc;
  wire [7:0] data;
  wire       ready;

  // 1 800 000 cycles of 12 MHz are 150 ms, more than the 120 ms that the
  // data sheet requires after the reset and after the sleep out.
  ili9341 #(
      .WAIT_CYCLES(1_800_000),
      .REPEAT     (1)
  ) display (
      .clk       (clk),
      .valid     (valid),
      .dc        (dc),
      .data      (data),
      .ready     (ready),
      .x         (x),
      .y         (y),
      .colour    (colour),
      .frame_done(frame_done)
  );

  display_spi display_bus (
      .clk  (clk),
      .valid(valid),
      .dc_in(dc),
      .data (data),
      .ready(ready),
      .cs_n (pmod2_12),
      .sck  (pmod2_9),
      .mosi (pmod2_11),
      .dc   (pmod2_3)
  );
endmodule
