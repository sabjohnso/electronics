// Wireworld on the POM-TFTLCD display: a torus of 60 x 80 cells, each a
// block of 4 x 4 pixels.  The start circuit (circuit.txt, in the read-only
// memory start_circuit) has clocks, two diodes, an OR gate and an
// exclusive-or gate.  Push S2 to start the circuit again.  Connect the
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
  localparam integer ADDR_WIDTH = $clog2(COLUMNS * ROWS);

  // A pulse in the first clock cycle after the FPGA starts.  S2 resets the
  // FPGA, so each push of S2 starts the circuit again.
  reg  started = 1'b0;
  wire start = !started;
  always @(posedge clk) started <= 1'b1;

  wire [ADDR_WIDTH-1:0] rom_addr;
  wire [1:0]            rom_data;
  wire [8:0]            x;
  wire [8:0]            y;
  wire [ADDR_WIDTH-1:0] cell_addr;
  wire [1:0]            cell_data;
  wire [15:0]           colour;
  wire                  frame_done;

  start_circuit circuit (
      .clk (clk),
      .addr(rom_addr),
      .data(rom_data)
  );

  wireworld_engine #(
      .WIDTH (COLUMNS),
      .HEIGHT(ROWS)
  ) engine (
      .clk       (clk),
      .start     (start),
      .frame_done(frame_done),
      .rom_addr  (rom_addr),
      .rom_data  (rom_data),
      .cell_addr (cell_addr),
      .cell_data (cell_data)
  );

  wireworld_view #(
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

  // The display bus.
  wire       valid;
  wire       dc_out;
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
      .dc        (dc_out),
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
      .dc_in(dc_out),
      .data (data),
      .ready(ready),
      .cs_n (pmod2_12),
      .sck  (pmod2_9),
      .mosi (pmod2_11),
      .dc   (pmod2_3)
  );
endmodule
