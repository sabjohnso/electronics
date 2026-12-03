// The division of a 32-bit <dividend> by the constant DIVISOR, for the
// ladder index of a price.  A <start> pulse takes the dividend; <ready>
// goes low, and after 32 / STEPS clock cycles it is high again with the
// <quotient> and <exact> (the remainder is 0).  Each cycle does STEPS steps
// of a restoring division: the bits of the dividend leave at the top and
// the bits of the quotient come in at the bottom.  More steps in a cycle
// make the division faster and the path of the logic longer.  32 must be a
// multiple of STEPS.
module tick_divider #(
    parameter integer DIVISOR = 100,
    parameter integer STEPS = 1
) (
    input  wire        clk,
    input  wire        start,
    input  wire [31:0] dividend,
    output wire        ready,
    output wire [31:0] quotient,
    output wire        exact
);
  localparam integer REMAINDER_BITS = $clog2(DIVISOR);
  localparam integer ROUNDS = 32 / STEPS;
  localparam [REMAINDER_BITS:0] DIVISOR_VALUE = DIVISOR[REMAINDER_BITS:0];

  reg [31:0]               bits = 32'd0;
  reg [REMAINDER_BITS-1:0] remainder = 0;
  reg [5:0]                rounds_left = 6'd0;

  assign ready    = rounds_left == 6'd0;
  assign quotient = bits;
  assign exact    = remainder == 0;

  always @(posedge clk) begin
    if (start) begin
      bits        <= dividend;
      remainder   <= 0;
      rounds_left <= ROUNDS[5:0];
    end else if (!ready) begin
      {remainder, bits} <= round(remainder, bits);
      rounds_left       <= rounds_left - 6'd1;
    end
  end

  // STEPS steps of the division, from the remainder and the bits so far.
  function automatic [REMAINDER_BITS+31:0] round(
      input [REMAINDER_BITS-1:0] remainder_in, input [31:0] bits_in);
    reg [REMAINDER_BITS:0]   trial;
    reg [REMAINDER_BITS-1:0] rest;
    reg [31:0]               shifted;
    integer                  i;
    begin
      rest    = remainder_in;
      shifted = bits_in;
      for (i = 0; i < STEPS; i = i + 1) begin
        trial   = {rest, shifted[31]};
        shifted = {shifted[30:0], 1'b0};
        if (trial >= DIVISOR_VALUE) begin
          trial      = trial - DIVISOR_VALUE;
          shifted[0] = 1'b1;
        end
        rest = trial[REMAINDER_BITS-1:0];
      end
      round = {rest, shifted};
    end
  endfunction
endmodule
