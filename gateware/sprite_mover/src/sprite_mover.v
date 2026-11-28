// Moves a square sprite of SIZE x SIZE pixels in an area of AREA_WIDTH x
// AREA_HEIGHT pixels, and asks for an update of only the changed part of
// the display at each move.
//
// The square starts at (0, 0) and moves by STEP pixels on each axis.  When
// the next position on an axis is outside the area, the direction on that
// axis reverses before the move, so the square bounces off the edges.
//
// A high <start> (for example frame_done of ili9341) starts the moves.
// Each move waits PERIOD_CYCLES clock cycles, then sets the new position
// on <sprite_x> and <sprite_y>, and pulses <window_start> with the window
// <x0> to <x1>, <y0> to <y1>: the bounding box of the old and the new
// square.  The next move waits for a high <window_done> (from
// window_writer) and then again for PERIOD_CYCLES.  <active> is high from
// the clock cycle after <start>, so that the top module can give the bus
// to window_writer.
module sprite_mover #(
    parameter integer AREA_WIDTH    = 240,
    parameter integer AREA_HEIGHT   = 320,
    parameter integer SIZE          = 32,
    parameter integer STEP          = 2,
    parameter integer PERIOD_CYCLES = 1
) (
    input  wire       clk,
    input  wire       start,
    input  wire       window_done,
    output reg  [8:0] sprite_x = 9'd0,
    output reg  [8:0] sprite_y = 9'd0,
    output reg        window_start = 1'b0,
    output reg  [8:0] x0 = 9'd0,
    output reg  [8:0] x1 = 9'd0,
    output reg  [8:0] y0 = 9'd0,
    output reg  [8:0] y1 = 9'd0,
    output wire       active
);
  localparam [1:0] IDLE = 2'd0, WAIT = 2'd1, BUSY = 2'd2;

  localparam integer MAX_X_VALUE = AREA_WIDTH - SIZE;
  localparam integer MAX_Y_VALUE = AREA_HEIGHT - SIZE;
  localparam integer LAST_PIXEL = SIZE - 1;
  localparam [8:0] MAX_X = MAX_X_VALUE[8:0];
  localparam [8:0] MAX_Y = MAX_Y_VALUE[8:0];
  localparam [8:0] D     = STEP[8:0];
  localparam [8:0] EDGE  = LAST_PIXEL[8:0];

  localparam integer WAIT_WIDTH = $clog2(PERIOD_CYCLES + 1);
  localparam integer LAST_WAIT = PERIOD_CYCLES - 1;

  reg [1:0] state = IDLE;
  reg       left = 1'b0;  // the square moves to lower x
  reg       up   = 1'b0;  // the square moves to lower y
  reg [WAIT_WIDTH-1:0] wait_count = 0;

  assign active = state != IDLE;

  // A reverse on an axis: the next position is outside 0 to the maximum.
  wire reverse_x = left ? sprite_x < D : {1'b0, sprite_x} + {1'b0, D} > {1'b0, MAX_X};
  wire reverse_y = up   ? sprite_y < D : {1'b0, sprite_y} + {1'b0, D} > {1'b0, MAX_Y};
  wire next_left = left ^ reverse_x;
  wire next_up   = up ^ reverse_y;
  wire [8:0] next_x = next_left ? sprite_x - D : sprite_x + D;
  wire [8:0] next_y = next_up ? sprite_y - D : sprite_y + D;

  always @(posedge clk) begin
    window_start <= 1'b0;
    case (state)
      IDLE:
        if (start) begin_wait();
      WAIT:
        if (wait_count == 0) begin
          move();
        end else begin
          wait_count <= wait_count - 1'b1;
        end
      default:  // BUSY
        if (window_done) begin_wait();
    endcase
  end

  task begin_wait;
    begin
      wait_count <= LAST_WAIT[WAIT_WIDTH-1:0];
      state      <= WAIT;
    end
  endtask

  task move;
    begin
      left         <= next_left;
      up           <= next_up;
      sprite_x     <= next_x;
      sprite_y     <= next_y;
      x0           <= next_left ? next_x : sprite_x;
      x1           <= (next_left ? sprite_x : next_x) + EDGE;
      y0           <= next_up ? next_y : sprite_y;
      y1           <= (next_up ? sprite_y : next_y) + EDGE;
      window_start <= 1'b1;
      state        <= BUSY;
    end
  endtask
endmodule
