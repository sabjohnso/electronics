// life_engine on a torus of 7 x 5 cells, twice: with the rule of Conway's
// game (B3/S23) and with Seeds (B2/S).  <use_seeds> selects the engine
// whose display port the outputs show; both get the same inputs.
// test_life_engine.cpp uses the same size.
module life_engine_tb (
    input  wire        clk,
    input  wire [15:0] seed,
    input  wire        seed_valid,
    input  wire        frame_done,
    input  wire        use_seeds,
    input  wire [5:0]  cell_addr,
    output wire        cell_alive
);
  wire conway_alive, seeds_alive;

  life_engine #(
      .WIDTH (7),
      .HEIGHT(5)
  ) conway (
      .clk       (clk),
      .seed      (seed),
      .seed_valid(seed_valid),
      .frame_done(frame_done),
      .cell_addr (cell_addr),
      .cell_alive(conway_alive)
  );

  life_engine #(
      .WIDTH  (7),
      .HEIGHT (5),
      .BIRTH  (9'b000000100),
      .SURVIVE(9'b000000000)
  ) seeds (
      .clk       (clk),
      .seed      (seed),
      .seed_valid(seed_valid),
      .frame_done(frame_done),
      .cell_addr (cell_addr),
      .cell_alive(seeds_alive)
  );

  assign cell_alive = use_seeds ? seeds_alive : conway_alive;
endmodule
