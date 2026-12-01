// One generation of a cellular automaton on a torus of WIDTH x HEIGHT cells
// of BITS bits each, with the Moore neighbourhood: the 8 neighbour positions
// of (x, y) are ((x + dx) mod WIDTH, (y + dy) mod HEIGHT).  The cell (x, y)
// is at the address y * WIDTH + x of both grid memories.  The rule is
// outside: life_step, wireworld_step and brain_step connect it.  The C++
// reference is torus::step in libs/torus.
//
// A <start> pulse while the module is idle computes the next grid from the
// current grid.  The memory of the current grid gives the cell at
// <read_addr> one clock cycle later on <read_data>.
//
// Three row buffers hold the rows above, at and below the row that the
// module computes.  The module reads each row once into the buffer below,
// one cell in each clock cycle, after the buffers move up by one row: first
// row HEIGHT - 1, then row 0, then the rows 1, 2, ... and at the end row 0
// again.  Then it computes the row, one cell in each clock cycle.  In each
// of these cycles, <centre> is the cell and <count> is the number of its
// neighbours with the value 1 (a live cell, an electron head, an on cell).
// The rule gives the next state of the cell on <next>, and the module
// writes it with <write_enable> high for one clock cycle.  After each cell,
// the three buffers rotate by one cell, so the cell and its neighbours are
// always at the same positions: x - 1 at the last position, x at the first
// and x + 1 at the second.  After WIDTH cells, the buffers are back in
// order.  When the memory has the last cell, <done> is high for one clock
// cycle.
//
// A generation takes about (HEIGHT + 2) * (WIDTH + 3) + HEIGHT * (WIDTH + 1)
// clock cycles: about 2 for each cell.
module moore_step #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter integer BITS = 1,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire                  start,
    output reg                   done = 1'b0,
    output reg  [ADDR_WIDTH-1:0] read_addr = 0,
    input  wire [BITS-1:0]       read_data,
    output wire [BITS-1:0]       centre,
    output wire [3:0]            count,
    input  wire [BITS-1:0]       next,
    output reg                   write_enable = 1'b0,
    output reg  [ADDR_WIDTH-1:0] write_addr = 0,
    output reg  [BITS-1:0]       write_data = {BITS{1'b0}}
);
  localparam integer COORD_WIDTH = $clog2(WIDTH > HEIGHT ? WIDTH : HEIGHT) + 1;
  localparam integer LAST_X_VALUE = WIDTH - 1;
  localparam integer LAST_Y_VALUE = HEIGHT - 1;
  localparam [COORD_WIDTH-1:0] LAST_X = LAST_X_VALUE[COORD_WIDTH-1:0];
  localparam [COORD_WIDTH-1:0] LAST_Y = LAST_Y_VALUE[COORD_WIDTH-1:0];
  localparam integer COUNTED_VALUE = 1;
  localparam [BITS-1:0] COUNTED = COUNTED_VALUE[BITS-1:0];
  localparam integer ROW_BITS = WIDTH * BITS;
  // The buffer positions of x - 1, x and x + 1 (mod WIDTH).
  localparam integer LEFT = WIDTH - 1;
  localparam integer RIGHT = 1 % WIDTH;
  // A row is computed after its third read: rows HEIGHT - 1, 0 and 1 come
  // before row 0.
  localparam [1:0] READS_BEFORE_COMPUTE = 2'd2;

  localparam [2:0] IDLE = 3'd0, MOVE_UP = 3'd1, READ = 3'd2, COMPUTE = 3'd3,
                   FINISH = 3'd4;

  reg [2:0]             state = IDLE;
  reg [ROW_BITS-1:0]    above = {ROW_BITS{1'b0}};
  reg [ROW_BITS-1:0]    middle = {ROW_BITS{1'b0}};
  reg [ROW_BITS-1:0]    below = {ROW_BITS{1'b0}};
  reg [COORD_WIDTH-1:0] read_row = 0;   // the row that the module reads
  reg [COORD_WIDTH-1:0] issue_x = 0;    // the next address to read
  reg                   issuing = 1'b0;
  reg [COORD_WIDTH-1:0] received = 0;   // the cells of the row in <below>
  reg [1:0]             rows_read = 2'd0;  // up to READS_BEFORE_COMPUTE
  reg [COORD_WIDTH-1:0] x = 0;          // the cell that the module computes
  reg [COORD_WIDTH-1:0] y = 0;
  // The read pipeline: the address register, then the memory.
  reg                   address_valid = 1'b0;
  reg                   data_valid = 1'b0;

  assign centre = at(middle, 0);
  assign count = counted(at(above, LEFT)) + counted(at(above, 0)) +
                 counted(at(above, RIGHT)) + counted(at(middle, LEFT)) +
                 counted(at(middle, RIGHT)) + counted(at(below, LEFT)) +
                 counted(at(below, 0)) + counted(at(below, RIGHT));

  always @(posedge clk) begin
    done          <= 1'b0;
    write_enable  <= 1'b0;
    address_valid <= state == READ && issuing;
    data_valid    <= address_valid;
    case (state)
      IDLE: begin
        if (start) begin
          read_row  <= LAST_Y;
          rows_read <= 2'd0;
          y         <= 0;
          state     <= MOVE_UP;
        end
      end
      MOVE_UP: begin
        above    <= middle;
        middle   <= below;
        issue_x  <= 0;
        issuing  <= 1'b1;
        received <= 0;
        state    <= READ;
      end
      READ: read_cell();
      COMPUTE: compute_cell();
      // The memory writes the last cell at this clock edge.
      FINISH: begin
        done  <= 1'b1;
        state <= IDLE;
      end
      default: state <= IDLE;
    endcase
  end

  // Gives the next address of <read_row>, and takes each cell that the
  // memory gives into <below>.  After the last cell of the row, the module
  // computes a row or reads the next one.
  task read_cell;
    begin
      if (issuing) begin
        read_addr <= address_of(issue_x, read_row);
        if (issue_x == LAST_X) issuing <= 1'b0;
        else issue_x <= issue_x + 1'b1;
      end
      if (data_valid) begin
        below    <= {read_data, below[ROW_BITS-1:BITS]};
        received <= received + 1'b1;
        if (received == LAST_X) row_complete();
      end
    end
  endtask

  task row_complete;
    begin
      read_row <= read_row == LAST_Y ? 0 : read_row + 1'b1;
      if (rows_read == READS_BEFORE_COMPUTE) begin
        x     <= 0;
        state <= COMPUTE;
      end else begin
        rows_read <= rows_read + 2'd1;
        state     <= MOVE_UP;
      end
    end
  endtask

  // Writes the next state of the cell (x, y) from the rule, and rotates the
  // buffers to the next cell.
  task compute_cell;
    begin
      write_enable <= 1'b1;
      write_addr   <= address_of(x, y);
      write_data   <= next;
      above        <= rotated(above);
      middle       <= rotated(middle);
      below        <= rotated(below);
      if (x != LAST_X) begin
        x <= x + 1'b1;
      end else if (y != LAST_Y) begin
        y     <= y + 1'b1;
        state <= MOVE_UP;
      end else begin
        state <= FINISH;
      end
    end
  endtask

  function automatic [BITS-1:0] at(input [ROW_BITS-1:0] row,
                                     input integer position);
    at = row[position * BITS +: BITS];
  endfunction

  function automatic [3:0] counted(input [BITS-1:0] value);
    counted = {3'd0, value == COUNTED};
  endfunction

  // The row moved by one cell to the lower positions; the first cell goes to
  // the last position.
  function automatic [ROW_BITS-1:0] rotated(input [ROW_BITS-1:0] row);
    rotated = {row[BITS-1:0], row[ROW_BITS-1:BITS]};
  endfunction

  function automatic [ADDR_WIDTH-1:0] address_of(input [COORD_WIDTH-1:0] cx,
                                                 input [COORD_WIDTH-1:0] cy);
    reg [31:0] address;
    begin
      address    = cy * WIDTH + {{(32 - COORD_WIDTH){1'b0}}, cx};
      address_of = address[ADDR_WIDTH-1:0];
    end
  endfunction
endmodule
