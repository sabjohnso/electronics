// The smallest design that uses a clock, a register and an output pin.
module blink (
    input  wire clk,
    output wire led
);
  reg [23:0] count = 0;

  always @(posedge clk) count <= count + 1;

  assign led = count[23];
endmodule
