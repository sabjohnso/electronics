// The RGB LED of the iCESugar fades in and out in cyan.  The hard PWM
// controller of the iCE40UP5K (SB_LEDDA_IP) makes the fade.  The logic of
// this design only writes the registers of the controller once, after the
// FPGA starts.
//
// Register addresses and values: iCE40 LED Driver Usage Guide, Appendix D.
module top (
    input  wire clk,          // 12 MHz
    output wire led_blue_n,   // RGB0 of the driver
    output wire led_red_n,    // RGB1 of the driver
    output wire led_green_n   // RGB2 of the driver
);
  wire [3:0] index;
  reg        entry_valid;
  reg  [3:0] entry_address;
  reg  [7:0] entry_data;

  // The register table: {address, value}.
  always @* begin
    entry_valid = 1'b1;
    case (index)
      // LEDDCR0: enable the controller (bit 7), 250 Hz PWM (bit 6).
      4'd0:    {entry_address, entry_data} = {4'b1000, 8'hc0};
      // LEDDBR: prescale N = Fsys / 64 kHz - 1 = 12 MHz / 64 kHz - 1.
      4'd1:    {entry_address, entry_data} = {4'b1001, 8'd187};
      // LEDDONR and LEDDOFR: on for 1.024 s, off for 1.024 s (0.032 s
      // steps).
      4'd2:    {entry_address, entry_data} = {4'b1010, 8'd32};
      4'd3:    {entry_address, entry_data} = {4'b1011, 8'd32};
      // LEDDBCRR: fade on (bit 7), the same fade for off (bit 6), and a
      // ramp of 1.024 s (rate 4'b0111).
      4'd4:    {entry_address, entry_data} = {4'b0101, 8'hc7};
      // LEDDBCFR: not used, because LEDDBCRR bit 6 applies its fade to the
      // off ramp too.
      4'd5:    {entry_address, entry_data} = {4'b0110, 8'h00};
      // LEDDPWRR, LEDDPWRG and LEDDPWRB: the brightness of red, green and
      // blue.  0 red, full green and full blue is cyan.
      4'd6:    {entry_address, entry_data} = {4'b0001, 8'h00};
      4'd7:    {entry_address, entry_data} = {4'b0010, 8'hff};
      4'd8:    {entry_address, entry_data} = {4'b0011, 8'hff};
      default: begin
        entry_valid = 1'b0;
        {entry_address, entry_data} = 12'h000;
      end
    endcase
  end

  wire       cs;
  wire       den;
  wire [3:0] address;
  wire [7:0] data;
  wire       done;

  bus_writer writer (
      .clk(clk),
      .index(index),
      .entry_valid(entry_valid),
      .entry_address(entry_address),
      .entry_data(entry_data),
      .cs(cs),
      .den(den),
      .address(address),
      .data(data),
      .done(done)
  );

  wire red_pwm;
  wire green_pwm;
  wire blue_pwm;

  // LEDDEXE starts the fade sequence when all the registers are written.
  // LEDDRST has no connection: nextpnr finds no wire for it on the
  // iCE40UP5K.
  SB_LEDDA_IP controller (
      .LEDDCS(cs),
      .LEDDCLK(clk),
      .LEDDDAT7(data[7]),
      .LEDDDAT6(data[6]),
      .LEDDDAT5(data[5]),
      .LEDDDAT4(data[4]),
      .LEDDDAT3(data[3]),
      .LEDDDAT2(data[2]),
      .LEDDDAT1(data[1]),
      .LEDDDAT0(data[0]),
      .LEDDADDR3(address[3]),
      .LEDDADDR2(address[2]),
      .LEDDADDR1(address[1]),
      .LEDDADDR0(address[0]),
      .LEDDDEN(den),
      .LEDDEXE(done),
      .PWMOUT0(red_pwm),
      .PWMOUT1(green_pwm),
      .PWMOUT2(blue_pwm),
      .LEDDON()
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
      .RGB0PWM(blue_pwm),
      .RGB1PWM(red_pwm),
      .RGB2PWM(green_pwm),
      .RGB0(led_blue_n),
      .RGB1(led_red_n),
      .RGB2(led_green_n)
  );
endmodule
