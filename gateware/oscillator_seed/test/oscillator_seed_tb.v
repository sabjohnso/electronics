// oscillator_seed over 4 periods of <slow>.  test_oscillator_seed.cpp uses
// the same value.
module oscillator_seed_tb (
    input  wire        clk,
    input  wire        slow,
    output wire [15:0] seed,
    output wire        valid
);
  oscillator_seed #(.PERIODS(4)) dut (
      .clk  (clk),
      .slow (slow),
      .seed (seed),
      .valid(valid)
  );
endmodule
