// pwm with a duty of 3 bits, so that a period is 8 clock cycles.
// test_pwm.cpp uses the same value.
module pwm_tb (
    input  wire       clk,
    input  wire [2:0] duty,
    output wire       out
);
  pwm #(.WIDTH(3)) dut (
      .clk(clk),
      .duty(duty),
      .out(out)
  );
endmodule
