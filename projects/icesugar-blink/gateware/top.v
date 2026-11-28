// The green LED of the iCESugar blinks once each second.
module top (
    input  wire clk,         // 12 MHz
    output wire led_green_n  // low turns the LED on
);
  wire on;

  // 6 000 000 cycles of 12 MHz are 0.5 s.
  blinker #(.HALF_PERIOD(6_000_000)) blinker (
      .clk(clk),
      .out(on)
  );

  assign led_green_n = ~on;
endmodule
