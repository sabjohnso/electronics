// wireworld_engine on a torus of 7 x 5 cells.  The start memory gives a
// cell one clock cycle after its address, as an EBR block does; the test
// writes it through <start_we> before the <start> pulse.
// test_wireworld_engine.cpp uses the same size.
module wireworld_engine_tb (
    input  wire       clk,
    input  wire       start_we,
    input  wire [5:0] start_addr,
    input  wire [1:0] start_cell,
    input  wire       start,
    input  wire       frame_done,
    input  wire [5:0] cell_addr,
    output wire [1:0] cell_data
);
  reg [1:0]  start_grid [0:34];
  reg [1:0]  rom_data;
  wire [5:0] rom_addr;

  always @(posedge clk) begin
    if (start_we) start_grid[start_addr] <= start_cell;
    rom_data <= start_grid[rom_addr];
  end

  wireworld_engine #(
      .WIDTH (7),
      .HEIGHT(5)
  ) dut (
      .clk       (clk),
      .start     (start),
      .frame_done(frame_done),
      .rom_addr  (rom_addr),
      .rom_data  (rom_data),
      .cell_addr (cell_addr),
      .cell_data (cell_data)
  );
endmodule
