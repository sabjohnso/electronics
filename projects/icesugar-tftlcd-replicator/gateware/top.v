// Replicator (B1357/S1357) on the POM-TFTLCD display: a cell is alive in the
// next generation when it has 1, 3, 5 or 7 live neighbours, dead or alive.
// A torus of 120 x 160 cells, each a block of 2 x 2 pixels
// (gateware/life_display).  Push S2 to start again with a new pattern.
// Connect the display connector of the module (J2) to PMOD2 of the
// iCESugar, as for icesugar-tftlcd.
module top (
    input  wire clk,       // 12 MHz
    output wire pmod2_12,  // CS (J2 pin 1), low selects the display
    output wire pmod2_11,  // MOSI (J2 pin 2)
    output wire pmod2_9,   // SCK (J2 pin 4), 6 MHz
    output wire pmod2_3    // D/C (J2 pin 10), high for data
);
  life_display #(
      .CELL   (2),
      .BIRTH  (9'b010101010),  // 1, 3, 5, 7
      .SURVIVE(9'b010101010)   // 1, 3, 5, 7
  ) game (
      .clk (clk),
      .cs_n(pmod2_12),
      .sck (pmod2_9),
      .mosi(pmod2_11),
      .dc  (pmod2_3)
  );
endmodule
