// Moves a pattern across a display of WIDTH columns (at most 512).  For
// the pixel in column <x> (less than WIDTH), <column> is the column of the
// pattern to show: (x + offset) mod WIDTH.  The offset starts at 0, and
// each rising edge of <clk> with <advance> high adds STEP (less than WIDTH)
// to it, modulo WIDTH.  Connect <advance> to the frame_done output of
// ili9341, so that the offset changes only between two frames.
module scroller #(
    parameter integer WIDTH = 240,
    parameter integer STEP  = 8
) (
    input  wire       clk,
    input  wire       advance,
    input  wire [8:0] x,
    output wire [8:0] column
);
  localparam [9:0] WIDE_WIDTH = WIDTH[9:0];
  localparam [9:0] WIDE_STEP  = STEP[9:0];

  reg [8:0] offset = 9'd0;

  wire [9:0] next_offset = {1'b0, offset} + WIDE_STEP;
  wire [9:0] sum         = {1'b0, x} + {1'b0, offset};

  assign column = wrap(sum);

  always @(posedge clk) begin
    if (advance) offset <= wrap(next_offset);
  end

  // <value> mod WIDTH, for a value less than 2 x WIDTH.
  function [8:0] wrap(input [9:0] value);
    reg [9:0] reduced;
    begin
      reduced = value >= WIDE_WIDTH ? value - WIDE_WIDTH : value;
      wrap = reduced[8:0];
    end
  endfunction
endmodule
