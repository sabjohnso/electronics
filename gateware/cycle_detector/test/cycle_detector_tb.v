// cycle_detector for grids of 7 x 5 cells of 2 bits.
// test_cycle_detector.cpp uses the same size.
module cycle_detector_tb (
    input  wire        clk,
    input  wire        cell_we,
    input  wire [5:0]  cell_addr,
    input  wire [1:0]  cell_data,
    input  wire        generation_done,
    output wire        periodic,
    output wire [31:0] period
);
  cycle_detector #(
      .CELLS(35),
      .BITS (2)
  ) dut (
      .clk            (clk),
      .cell_we        (cell_we),
      .cell_addr      (cell_addr),
      .cell_data      (cell_data),
      .generation_done(generation_done),
      .periodic       (periodic),
      .period         (period)
  );
endmodule
