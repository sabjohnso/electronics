// The breathing RGB LED of icesugar-rgb-breathe, with the constant-current
// LED driver of the iCE40UP5K (the hard block SB_RGBA_DRV) in place of
// plain output pins.
module top (
    input  wire clk,          // 12 MHz
    output wire led_blue_n,   // RGB0 of the driver
    output wire led_red_n,    // RGB1 of the driver
    output wire led_green_n   // RGB2 of the driver
);
  // One breath is 2 x 255 brightness steps of 47 000 cycles: 23 970 000
  // cycles of 12 MHz, or approximately 2 s.
  localparam integer STEP_CYCLES   = 47_000;
  localparam integer BREATH_CYCLES = 2 * 255 * STEP_CYCLES;

  wire [7:0] brightness;
  wire       on;
  wire [2:0] colour;

  triangle #(
      .WIDTH(8),
      .STEP_CYCLES(STEP_CYCLES)
  ) ramp (
      .clk(clk),
      .level(brightness)
  );

  // 12 MHz / 256 is approximately 47 kHz, below the 64 kHz maximum of the
  // PWM inputs of the driver.
  pwm #(.WIDTH(8)) modulator (
      .clk(clk),
      .duty(brightness),
      .out(on)
  );

  colour_step #(.STEP_CYCLES(BREATH_CYCLES)) stepper (
      .clk(clk),
      .colour(colour)
  );

  // The driver sinks a constant current into an output while its PWM input
  // is high, so no inverter is necessary.  Half current mode with
  // "0b000001" gives 2 mA for each channel (iCE40 LED Driver Usage Guide).
  // The driver takes 100 us after CURREN goes high to reach a stable
  // current.
  SB_RGBA_DRV #(
      .CURRENT_MODE("0b1"),
      .RGB0_CURRENT("0b000001"),
      .RGB1_CURRENT("0b000001"),
      .RGB2_CURRENT("0b000001")
  ) driver (
      .CURREN(1'b1),
      .RGBLEDEN(1'b1),
      .RGB0PWM(colour[2] & on),  // blue
      .RGB1PWM(colour[0] & on),  // red
      .RGB2PWM(colour[1] & on),  // green
      .RGB0(led_blue_n),
      .RGB1(led_red_n),
      .RGB2(led_green_n)
  );
endmodule
