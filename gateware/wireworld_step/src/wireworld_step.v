// One generation of Wireworld on a torus of WIDTH x HEIGHT cells, as
// wireworld::step in libs/wireworld.  Each cell has the 2-bit code of
// wireworld::Cell: 0 empty, 1 electron head, 2 electron tail, 3 conductor.
// The 8 neighbour positions of (x, y) are ((x + dx) mod WIDTH,
// (y + dy) mod HEIGHT).  The cell (x, y) is at the address y * WIDTH + x of
// both grid memories.
//
// A <start> pulse while the module is idle computes the next grid from the
// current grid.  The memory of the current grid gives the cell at
// <read_addr> one clock cycle later on <read_data>.  The module writes each
// cell of the next grid with <write_enable> high for one clock cycle.  When
// the memory has the last cell, <done> is high for one clock cycle.
//
// For each cell, the module reads the 9 cells of the 3 x 3 block around it,
// in 3 clock cycles each: 27 cycles and a write for each cell, as
// life_step.
module wireworld_step #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire                  start,
    output reg                   done = 1'b0,
    output reg  [ADDR_WIDTH-1:0] read_addr = 0,
    input  wire [1:0]            read_data,
    output reg                   write_enable = 1'b0,
    output reg  [ADDR_WIDTH-1:0] write_addr = 0,
    output reg  [1:0]            write_data = 2'd0
);
  localparam [1:0] EMPTY = 2'd0, HEAD = 2'd1, TAIL = 2'd2, CONDUCTOR = 2'd3;

  localparam integer COORD_WIDTH = $clog2(WIDTH > HEIGHT ? WIDTH : HEIGHT) + 1;
  localparam integer LAST_X_VALUE = WIDTH - 1;
  localparam integer LAST_Y_VALUE = HEIGHT - 1;
  localparam [COORD_WIDTH-1:0] LAST_X = LAST_X_VALUE[COORD_WIDTH-1:0];
  localparam [COORD_WIDTH-1:0] LAST_Y = LAST_Y_VALUE[COORD_WIDTH-1:0];

  localparam [2:0] IDLE = 3'd0, ADDRESS = 3'd1, WAIT = 3'd2, READ = 3'd3,
                   FINISH = 3'd4;

  reg [2:0]             state = IDLE;
  reg [COORD_WIDTH-1:0] x = 0;           // the cell
  reg [COORD_WIDTH-1:0] y = 0;
  reg [1:0]             dx = 2'd0;       // the position in the 3 x 3 block:
  reg [1:0]             dy = 2'd0;       // 0, 1, 2 for -1, 0, +1
  reg [3:0]             heads = 4'd0;    // the heads among the neighbours
  reg [1:0]             centre = EMPTY;  // the cell itself

  wire last_position = dx == 2'd2 && dy == 2'd2;
  wire is_centre = dx == 2'd1 && dy == 2'd1;
  wire [3:0] is_head = {3'd0, read_data == HEAD};

  always @(posedge clk) begin
    done         <= 1'b0;
    write_enable <= 1'b0;
    case (state)
      IDLE: begin
        if (start) begin
          x     <= 0;
          y     <= 0;
          state <= ADDRESS;
        end
      end
      ADDRESS: begin
        if (dx == 2'd0 && dy == 2'd0) heads <= 4'd0;
        read_addr <= address_of(wrap(x, dx, LAST_X), wrap(y, dy, LAST_Y));
        state     <= WAIT;
      end
      WAIT: state <= READ;
      READ: begin
        if (is_centre) centre <= read_data;
        else heads <= heads + is_head;
        if (!last_position) begin
          next_position();
          state <= ADDRESS;
        end else begin
          write_cell();
        end
      end
      // The memory writes the last cell at this clock edge.
      FINISH: begin
        done  <= 1'b1;
        state <= IDLE;
      end
      default: state <= IDLE;
    endcase
  end

  // The next position of the 3 x 3 block, row by row.
  task next_position;
    if (dx == 2'd2) begin
      dx <= 2'd0;
      dy <= dy + 2'd1;
    end else begin
      dx <= dx + 2'd1;
    end
  endtask

  // Writes the next state of the cell, with the head count of the last
  // read, and goes to the next cell.
  task write_cell;
    begin
      write_enable <= 1'b1;
      write_addr   <= address_of(x, y);
      write_data   <= next_state(centre, heads + is_head);
      dx           <= 2'd0;
      dy           <= 2'd0;
      if (x != LAST_X) begin
        x     <= x + 1'b1;
        state <= ADDRESS;
      end else if (y != LAST_Y) begin
        x     <= 0;
        y     <= y + 1'b1;
        state <= ADDRESS;
      end else begin
        state <= FINISH;
      end
    end
  endtask

  function automatic [1:0] next_state(input [1:0] old, input [3:0] count);
    case (old)
      HEAD:      next_state = TAIL;
      TAIL:      next_state = CONDUCTOR;
      CONDUCTOR: next_state = count == 4'd1 || count == 4'd2 ? HEAD : CONDUCTOR;
      default:   next_state = EMPTY;
    endcase
  endfunction

  // coordinate - 1, coordinate or coordinate + 1 (for offset 0, 1, 2),
  // modulo last + 1.
  function automatic [COORD_WIDTH-1:0] wrap(input [COORD_WIDTH-1:0] coordinate,
                                            input [1:0] offset,
                                            input [COORD_WIDTH-1:0] last);
    case (offset)
      2'd0:    wrap = coordinate == 0 ? last : coordinate - 1'b1;
      2'd2:    wrap = coordinate == last ? 0 : coordinate + 1'b1;
      default: wrap = coordinate;
    endcase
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
