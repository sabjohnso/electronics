// sprite_mover for an area of 20 x 16 pixels, a square of 4 pixels, a step
// of 3 pixels and a period of 10 clock cycles.  test_sprite_mover.cpp uses
// the same values.
module sprite_mover_tb (
    input  wire       clk,
    input  wire       start,
    input  wire       window_done,
    output wire [8:0] sprite_x,
    output wire [8:0] sprite_y,
    output wire       window_start,
    output wire [8:0] x0,
    output wire [8:0] x1,
    output wire [8:0] y0,
    output wire [8:0] y1,
    output wire       active
);
  sprite_mover #(
      .AREA_WIDTH(20),
      .AREA_HEIGHT(16),
      .SIZE(4),
      .STEP(3),
      .PERIOD_CYCLES(10)
  ) dut (
      .clk(clk),
      .start(start),
      .window_done(window_done),
      .sprite_x(sprite_x),
      .sprite_y(sprite_y),
      .window_start(window_start),
      .x0(x0),
      .x1(x1),
      .y0(y0),
      .y1(y1),
      .active(active)
  );
endmodule
