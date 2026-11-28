// Set the colour of the RGB LED of the iCESugar from the computer.  Send
// text to the serial port of the debugger at 115200 baud, 8N1:
//
//   k r g b y c m w   off, red, green, blue, yellow, cyan, magenta, white
//   #rrggbb           any colour, for example #ff8000 for orange
module top (
    input  wire clk,          // 12 MHz
    input  wire uart_rx,      // from the debugger
    output wire led_blue_n,   // RGB0 of the driver
    output wire led_red_n,    // RGB1 of the driver
    output wire led_green_n   // RGB2 of the driver
);
  // 12 MHz / 115200 baud is 104.2 cycles for each bit, 0.2 % from 104.
  wire [7:0] received;
  wire       received_valid;

  uart_rx #(.CLKS_PER_BIT(104)) receiver (
      .clk(clk),
      .rx(uart_rx),
      .data(received),
      .valid(received_valid)
  );

  wire [7:0] red;
  wire [7:0] green;
  wire [7:0] blue;

  colour_command command (
      .clk(clk),
      .data(received),
      .valid(received_valid),
      .red(red),
      .green(green),
      .blue(blue)
  );

  wire red_on;
  wire green_on;
  wire blue_on;

  pwm #(.WIDTH(8)) red_pwm (
      .clk(clk),
      .duty(red),
      .out(red_on)
  );
  pwm #(.WIDTH(8)) green_pwm (
      .clk(clk),
      .duty(green),
      .out(green_on)
  );
  pwm #(.WIDTH(8)) blue_pwm (
      .clk(clk),
      .duty(blue),
      .out(blue_on)
  );

  // The same driver settings as icesugar-rgb-hard-driver: 2 mA for each
  // channel.
  SB_RGBA_DRV #(
      .CURRENT_MODE("0b1"),
      .RGB0_CURRENT("0b000001"),
      .RGB1_CURRENT("0b000001"),
      .RGB2_CURRENT("0b000001")
  ) driver (
      .CURREN(1'b1),
      .RGBLEDEN(1'b1),
      .RGB0PWM(blue_on),
      .RGB1PWM(red_on),
      .RGB2PWM(green_on),
      .RGB0(led_blue_n),
      .RGB1(led_red_n),
      .RGB2(led_green_n)
  );
endmodule
