// life_step on a torus of 7 x 5 cells, twice: with the rule of Conway's
// game (B3/S23) and with Seeds (B2/S).  <use_seeds> selects the stepper
// that <start> starts and whose next grid <peek_addr> reads.  The test
// writes the current grid through <load_we>.  The memory of the current
// grid gives a cell one clock cycle after its address, as an EBR block
// does.  test_life_step.cpp uses the same size.
module life_step_tb (
    input  wire       clk,
    input  wire       load_we,
    input  wire [5:0] load_addr,
    input  wire       load_data,
    input  wire       use_seeds,
    input  wire       start,
    output wire       done,
    input  wire [5:0] peek_addr,
    output wire       peek_data
);
  reg current [0:34];

  always @(posedge clk) begin
    if (load_we) current[load_addr] <= load_data;
  end

  wire conway_done, seeds_done, conway_peek, seeds_peek;

  stepper_with_memory #(
      .BIRTH  (9'b000001000),
      .SURVIVE(9'b000001100)
  ) conway (
      .clk      (clk),
      .current  (current),
      .start    (start && !use_seeds),
      .done     (conway_done),
      .peek_addr(peek_addr),
      .peek_data(conway_peek)
  );

  stepper_with_memory #(
      .BIRTH  (9'b000000100),
      .SURVIVE(9'b000000000)
  ) seeds (
      .clk      (clk),
      .current  (current),
      .start    (start && use_seeds),
      .done     (seeds_done),
      .peek_addr(peek_addr),
      .peek_data(seeds_peek)
  );

  assign done      = use_seeds ? seeds_done : conway_done;
  assign peek_data = use_seeds ? seeds_peek : conway_peek;
endmodule

// One life_step with a read port on the current grid and a next grid of its
// own.
module stepper_with_memory #(
    parameter [8:0] BIRTH = 9'b000001000,
    parameter [8:0] SURVIVE = 9'b000001100
) (
    input  wire       clk,
    input  wire       current [0:34],
    input  wire       start,
    output wire       done,
    input  wire [5:0] peek_addr,
    output wire       peek_data
);
  reg        next [0:34];
  reg        read_data;
  wire [5:0] read_addr;
  wire       write_enable;
  wire [5:0] write_addr;
  wire       write_data;

  always @(posedge clk) read_data <= current[read_addr];

  always @(posedge clk) begin
    if (write_enable) next[write_addr] <= write_data;
  end

  assign peek_data = next[peek_addr];

  life_step #(
      .WIDTH  (7),
      .HEIGHT (5),
      .BIRTH  (BIRTH),
      .SURVIVE(SURVIVE)
  ) dut (
      .clk         (clk),
      .start       (start),
      .done        (done),
      .read_addr   (read_addr),
      .read_data   (read_data),
      .write_enable(write_enable),
      .write_addr  (write_addr),
      .write_data  (write_data)
  );
endmodule
