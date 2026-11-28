// window_writer with a pixel source whose colour at (x, y) is {y, x}, low 8
// bits of each.  test_window_writer.cpp uses the same rule.
module window_writer_tb (
    input  wire       clk,
    input  wire       start,
    input  wire [8:0] x0,
    input  wire [8:0] x1,
    input  wire [8:0] y0,
    input  wire [8:0] y1,
    input  wire       ready,
    output wire       valid,
    output wire       dc,
    output wire [7:0] data,
    output wire       done
);
  wire [8:0] x;
  wire [8:0] y;

  window_writer dut (
      .clk(clk),
      .start(start),
      .x0(x0),
      .x1(x1),
      .y0(y0),
      .y1(y1),
      .ready(ready),
      .valid(valid),
      .dc(dc),
      .data(data),
      .x(x),
      .y(y),
      .colour({y[7:0], x[7:0]}),
      .done(done)
  );
endmodule
