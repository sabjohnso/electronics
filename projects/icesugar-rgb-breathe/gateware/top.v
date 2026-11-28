// The RGB LED of the iCESugar "breathes": each colour becomes bright and
// then dark in 2 s, and then the next colour starts.
module top (
    input  wire clk,          // 12 MHz
    output wire led_red_n,    // low turns the channel on
    output wire led_green_n,
    output wire led_blue_n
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

  pwm #(.WIDTH(8)) modulator (
      .clk(clk),
      .duty(brightness),
      .out(on)
  );

  // The colour changes when the brightness is back at 0.
  colour_step #(.STEP_CYCLES(BREATH_CYCLES)) stepper (
      .clk(clk),
      .colour(colour)
  );

  // The LED has a common anode, so a low pin turns a channel on.
  assign led_red_n   = ~(colour[0] & on);
  assign led_green_n = ~(colour[1] & on);
  assign led_blue_n  = ~(colour[2] & on);
endmodule
