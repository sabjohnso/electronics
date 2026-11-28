// scroller for a width of 240 pixels and a step of 7 pixels.
// test_scroller.cpp uses the same values.
module scroller_tb (
    input  wire       clk,
    input  wire       advance,
    input  wire [8:0] x,
    output wire [8:0] column
);
  scroller #(
      .WIDTH(240),
      .STEP(7)
  ) dut (
      .clk(clk),
      .advance(advance),
      .x(x),
      .column(column)
  );
endmodule
