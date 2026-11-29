// life_step on a torus of 7 x 5 cells.  The test writes the current grid
// through <load_we> and reads the next grid through <peek_addr>.  The memory
// of the current grid gives a cell one clock cycle after its address, as an
// EBR block does.  test_life_step.cpp uses the same size.
module life_step_tb (
    input  wire       clk,
    input  wire       load_we,
    input  wire [5:0] load_addr,
    input  wire       load_data,
    input  wire       start,
    output wire       done,
    input  wire [5:0] peek_addr,
    output wire       peek_data
);
  reg        current [0:34];
  reg        next [0:34];
  reg        read_data;
  wire [5:0] read_addr;
  wire       write_enable;
  wire [5:0] write_addr;
  wire       write_data;

  always @(posedge clk) begin
    if (load_we) current[load_addr] <= load_data;
    read_data <= current[read_addr];
  end

  always @(posedge clk) begin
    if (write_enable) next[write_addr] <= write_data;
  end

  assign peek_data = next[peek_addr];

  life_step #(
      .WIDTH (7),
      .HEIGHT(5)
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
