// Switches 1, 2 and 3 of the DIP switch S1 turn the red, green and blue
// channels of the RGB LED on and off.  Each switch needs a jumper cap on
// PMOD4: p18-s1, p19-s2 and p20-s3.
//
// A switch in the ON position gives a low level, and a low output turns an
// LED channel on, so each switch pin drives its channel directly.  The
// internal pull-up resistor of each switch pin keeps the pin high when its
// cap is not in place, so that the channel stays off.
module top (
    input  wire sw1,          // low when the switch is ON
    input  wire sw2,
    input  wire sw3,
    output wire led_red_n,    // low turns the channel on
    output wire led_green_n,
    output wire led_blue_n
);
  // PIN_TYPE 6'b0000_01: a plain input, with no output.
  SB_IO #(
      .PIN_TYPE(6'b0000_01),
      .PULLUP  (1'b1)
  ) switch1 (
      .PACKAGE_PIN(sw1),
      .D_IN_0     (led_red_n)
  );

  SB_IO #(
      .PIN_TYPE(6'b0000_01),
      .PULLUP  (1'b1)
  ) switch2 (
      .PACKAGE_PIN(sw2),
      .D_IN_0     (led_green_n)
  );

  SB_IO #(
      .PIN_TYPE(6'b0000_01),
      .PULLUP  (1'b1)
  ) switch3 (
      .PACKAGE_PIN(sw3),
      .D_IN_0     (led_blue_n)
  );
endmodule
