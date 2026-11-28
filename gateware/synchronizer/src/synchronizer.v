// Brings an asynchronous input, for example a switch or a serial line,
// into the clock domain of <clk>.  The first flip-flop takes the level of
// <in> at a rising edge of <clk>, and <out> shows that level after the next
// rising edge.  The first flip-flop can go metastable when <in> changes
// near a clock edge; the second flip-flop gives it one clock cycle to
// settle.
//
// Both flip-flops start high, the idle level of an input with a pull-up
// resistor.
module synchronizer (
    input  wire clk,
    input  wire in,
    output reg  out = 1'b1
);
  reg in_meta = 1'b1;

  always @(posedge clk) begin
    in_meta <= in;
    out     <= in_meta;
  end
endmodule
