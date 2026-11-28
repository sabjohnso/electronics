// triangle with a level of 3 bits (0 to 7) and a step of 2 clock cycles.
// test_triangle.cpp uses the same values.
module triangle_tb (
    input  wire       clk,
    output wire [2:0] level
);
  triangle #(
      .WIDTH(3),
      .STEP_CYCLES(2)
  ) dut (
      .clk(clk),
      .level(level)
  );
endmodule
