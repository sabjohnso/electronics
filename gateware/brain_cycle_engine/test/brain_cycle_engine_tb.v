// brain_cycle_engine on a torus of 7 x 5 cells.
// test_brain_cycle_engine.cpp uses the same size.
module brain_cycle_engine_tb (
    input  wire        clk,
    input  wire [15:0] seed,
    input  wire        seed_valid,
    input  wire        frame_done,
    input  wire [5:0]  cell_addr,
    output wire [1:0]  cell_data,
    output wire        periodic,
    output wire [31:0] period
);
  brain_cycle_engine #(
      .WIDTH (7),
      .HEIGHT(5)
  ) dut (
      .clk       (clk),
      .seed      (seed),
      .seed_valid(seed_valid),
      .frame_done(frame_done),
      .cell_addr (cell_addr),
      .cell_data (cell_data),
      .periodic  (periodic),
      .period    (period)
  );
endmodule
