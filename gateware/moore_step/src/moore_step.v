// One generation of a cellular automaton on a torus of WIDTH x HEIGHT cells
// of BITS bits each, with the Moore neighbourhood: the 8 neighbour positions
// of (x, y) are ((x + dx) mod WIDTH, (y + dy) mod HEIGHT).  The cell (x, y)
// is at the address y * WIDTH + x of both grid memories.  The rule is
// outside: life_step and wireworld_step connect it.
//
// A <start> pulse while the module is idle computes the next grid from the
// current grid.  The memory of the current grid gives the cell at
// <read_addr> one clock cycle later on <read_data>.  For each cell, the
// module reads the 9 cells of the 3 x 3 block around it, in 3 clock cycles
// each.  After the last read, <centre> is the cell and <count> is the
// number of its neighbours with the value 1 (a live cell, an electron head).
// In the same clock cycle, the rule gives the next state of the cell on
// <next>, and the module writes it with <write_enable> high for one clock
// cycle: 27 cycles and a write for each cell.  When the memory has the last
// cell, <done> is high for one clock cycle.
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
    output reg  [BITS-1:0]       centre = {BITS{1'b0}},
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

  localparam [2:0] IDLE = 3'd0, ADDRESS = 3'd1, WAIT = 3'd2, READ = 3'd3,
                   FINISH = 3'd4;

  reg [2:0]             state = IDLE;
  reg [COORD_WIDTH-1:0] x = 0;           // the cell
  reg [COORD_WIDTH-1:0] y = 0;
  reg [1:0]             dx = 2'd0;       // the position in the 3 x 3 block:
  reg [1:0]             dy = 2'd0;       // 0, 1, 2 for -1, 0, +1
  reg [3:0]             neighbours = 4'd0;

  wire last_position = dx == 2'd2 && dy == 2'd2;
  wire is_centre = dx == 2'd1 && dy == 2'd1;
  wire [3:0] is_counted = {3'd0, read_data == COUNTED};

  // With the read of the last position, the count of all 8 neighbours.
  assign count = neighbours + is_counted;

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
        if (dx == 2'd0 && dy == 2'd0) neighbours <= 4'd0;
        read_addr <= address_of(wrap(x, dx, LAST_X), wrap(y, dy, LAST_Y));
        state     <= WAIT;
      end
      WAIT: state <= READ;
      READ: begin
        if (is_centre) centre <= read_data;
        else neighbours <= count;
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

  // Writes the next state of the cell from the rule, and goes to the next
  // cell.
  task write_cell;
    begin
      write_enable <= 1'b1;
      write_addr   <= address_of(x, y);
      write_data   <= next;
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
