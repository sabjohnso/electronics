// The RGB LED of the iCESugar goes to its next on/off colour each time
// switch 1 of the DIP switch S1 changes position: off, red, green, yellow,
// blue, magenta, cyan, white, then off again.
module top (
    input  wire clk,          // 12 MHz
    input  wire sw1,          // low when the switch is ON
    output wire led_red_n,    // low turns the channel on
    output wire led_green_n,
    output wire led_blue_n
);
  wire       position;
  wire       moved;
  wire [2:0] colour;

  // 120 000 cycles of 12 MHz are 10 ms, longer than the contact bounce.
  debouncer #(.STABLE_CYCLES(120_000)) switch (
      .clk(clk),
      .in (sw1),
      .out(position)
  );

  change_pulse mover (
      .clk  (clk),
      .level(position),
      .pulse(moved)
  );

  colour_counter counter (
      .clk    (clk),
      .advance(moved),
      .colour (colour)
  );

  // The LED has a common anode, so a low pin turns a channel on.
  assign led_red_n   = ~colour[0];
  assign led_green_n = ~colour[1];
  assign led_blue_n  = ~colour[2];
endmodule
