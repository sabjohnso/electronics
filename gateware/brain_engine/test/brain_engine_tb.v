// brain_engine on a torus of 7 x 5 cells.  test_brain_engine.cpp uses the
// same size.
module brain_engine_tb (
    input  wire        clk,
    input  wire [15:0] seed,
    input  wire        seed_valid,
    input  wire        frame_done,
    input  wire        run_free,
    input  wire [5:0]  cell_addr,
    output wire [1:0]  cell_data,
    output wire        generation_we,
    output wire [5:0]  generation_addr,
    output wire [1:0]  generation_data,
    output wire        generation_done
);
  brain_engine #(
      .WIDTH (7),
      .HEIGHT(5)
  ) dut (
      .clk       (clk),
      .seed      (seed),
      .seed_valid(seed_valid),
      .frame_done(frame_done),
      .run_free  (run_free),
      .cell_addr (cell_addr),
      .cell_data (cell_data),
      .generation_we  (generation_we),
      .generation_addr(generation_addr),
      .generation_data(generation_data),
      .generation_done(generation_done)
  );
endmodule
