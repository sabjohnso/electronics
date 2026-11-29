// life_seed for a grid of 20 x 15 cells.  test_life_seed.cpp uses the same
// size.
module life_seed_tb (
    input  wire       clk,
    input  wire [15:0] seed,
    input  wire       start,
    output wire       done,
    output wire       write_enable,
    output wire [8:0] write_addr,
    output wire       write_data
);
  life_seed #(
      .WIDTH (20),
      .HEIGHT(15)
  ) dut (
      .clk         (clk),
      .seed        (seed),
      .start       (start),
      .done        (done),
      .write_enable(write_enable),
      .write_addr  (write_addr),
      .write_data  (write_data)
  );
endmodule
