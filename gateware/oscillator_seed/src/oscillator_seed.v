// A seed from a slow oscillator that is independent of <clk>, for example
// SB_LFOSC: the number of <clk> cycles in PERIODS periods of <slow>, from
// one rising edge of <slow> to the rising edge PERIODS periods later.  The
// frequency and the jitter of the oscillator change that number from one
// start of the FPGA to the next.
//
// <seed> holds the low 16 bits of the count, or 1 if they are 0, so that a
// linear-feedback shift register can start with it.  <valid> is high for
// one clock cycle when <seed> has its value.  A synchronizer brings <slow>
// into the clock domain; it delays both edges by the same time, so the
// count does not change.  The synchronizer starts high, so the first
// rising edge that counts comes after a low level of at least 2 cycles.
module oscillator_seed #(
    parameter integer PERIODS = 16
) (
    input  wire        clk,
    input  wire        slow,
    output reg  [15:0] seed = 16'd1,
    output reg         valid = 1'b0
);
  localparam [1:0] WAIT_FIRST = 2'd0, COUNT = 2'd1, DONE = 2'd2;

  wire       slow_sync;
  reg        previous = 1'b1;  // the synchronizer starts high
  reg [1:0]  state = WAIT_FIRST;
  reg [15:0] count = 16'd0;
  reg [7:0]  edges = 8'd0;     // the rising edges after the first one

  wire rising = slow_sync && !previous;

  synchronizer slow_synchronizer (
      .clk(clk),
      .in (slow),
      .out(slow_sync)
  );

  always @(posedge clk) begin
    previous <= slow_sync;
    valid    <= 1'b0;
    case (state)
      WAIT_FIRST: begin
        if (rising) begin
          count <= 16'd1;
          edges <= 8'd0;
          state <= COUNT;
        end
      end
      COUNT: begin
        if (rising && edges == PERIODS[7:0] - 8'd1) begin
          seed  <= count == 16'd0 ? 16'd1 : count;
          valid <= 1'b1;
          state <= DONE;
        end else begin
          count <= count + 16'd1;
          if (rising) edges <= edges + 8'd1;
        end
      end
      default: ;  // DONE: the seed stays
    endcase
  end
endmodule
