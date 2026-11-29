// life_engine on a torus of 7 x 5 cells.  test_life_engine.cpp uses the
// same size.
module life_engine_tb (
    input  wire       clk,
    input  wire [15:0] seed,
    input  wire       seed_valid,
    input  wire       frame_done,
    input  wire [5:0] cell_addr,
    output wire       cell_alive
);
  life_engine #(
      .WIDTH (7),
      .HEIGHT(5)
  ) dut (
      .clk       (clk),
      .seed      (seed),
      .seed_valid(seed_valid),
      .frame_done(frame_done),
      .cell_addr (cell_addr),
      .cell_alive(cell_alive)
  );
endmodule
