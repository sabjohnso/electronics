// The RGB LED of the iCESugar shows its 8 on/off colours in turn, one
// colour each second: off, red, green, yellow, blue, magenta, cyan, white.
module top (
    input  wire clk,          // 12 MHz
    output wire led_red_n,    // low turns the channel on
    output wire led_green_n,
    output wire led_blue_n
);
  wire [2:0] colour;

  // 12 000 000 cycles of 12 MHz are 1 s.
  colour_step #(.STEP_CYCLES(12_000_000)) stepper (
      .clk(clk),
      .colour(colour)
  );

  // The LED has a common anode, so a low pin turns a channel on.
  assign led_red_n   = ~colour[0];
  assign led_green_n = ~colour[1];
  assign led_blue_n  = ~colour[2];
endmodule
