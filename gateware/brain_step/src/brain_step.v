// One generation of Brian's Brain on a torus of WIDTH x HEIGHT cells, as
// brians_brain::step in libs/brians_brain.  Each cell has the 2-bit code of
// brians_brain::Cell: 0 off, 1 on, 2 dying.
//
// moore_step does the scan, with 2-bit cells, and counts the on cells among
// the neighbours.  The ports have the same meaning as there: a <start>
// pulse computes the next grid, the memory of the current grid gives the
// cell at <read_addr> one clock cycle later on <read_data>, the module
// writes each cell of the next grid with <write_enable>, and <done> follows
// the last write.  27 cycles and a write for each cell.
module brain_step #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire                  start,
    output wire                  done,
    output wire [ADDR_WIDTH-1:0] read_addr,
    input  wire [1:0]            read_data,
    output wire                  write_enable,
    output wire [ADDR_WIDTH-1:0] write_addr,
    output wire [1:0]            write_data
);
  localparam [1:0] OFF = 2'd0, ON = 2'd1, DYING = 2'd2;

  wire [1:0] centre;
  wire [3:0] on_neighbours;
  reg  [1:0] next;

  always @(*) begin
    case (centre)
      ON:      next = DYING;
      DYING:   next = OFF;
      default: next = on_neighbours == 4'd2 ? ON : OFF;
    endcase
  end

  moore_step #(
      .WIDTH (WIDTH),
      .HEIGHT(HEIGHT),
      .BITS  (2)
  ) scan (
      .clk         (clk),
      .start       (start),
      .done        (done),
      .read_addr   (read_addr),
      .read_data   (read_data),
      .centre      (centre),
      .count       (on_neighbours),
      .next        (next),
      .write_enable(write_enable),
      .write_addr  (write_addr),
      .write_data  (write_data)
  );
endmodule
