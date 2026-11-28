// The byte stream that sets up an ILI9341 display controller and then
// fills the display memory once, for a WIDTH x HEIGHT display (each at most
// 512).  Connect <valid>, <dc>, <data> and <ready> to spi_tx.
//
// The stream starts with a wait (power on), then the software reset, a
// wait, the sleep out command and a wait.  Each wait is WAIT_CYCLES clock
// cycles from the acceptance of the previous byte.  The data sheet requires
// 120 ms after the reset and after the sleep out.  Then come the pixel
// format (16 bits), the memory access control, the display on command, the
// address window of the full display and the memory write command.
//
// After the setup, the stream has two bytes for each pixel, high byte first,
// in rows from the top and from the left.  <x> and <y> give the position of
// the pixel.  The pixel source gives its red-green-blue (RGB) 5-6-5
// <colour> in the same clock cycle.
//
// After the last pixel of a frame, <frame_done> is high for one clock
// cycle.  With REPEAT = 0, the stream then ends.  With REPEAT = 1, it sends
// the memory write command and the next frame, again for each frame.  A
// pixel source can change its pattern at <frame_done>, so that a frame
// never shows two patterns.
module ili9341 #(
    parameter integer WIDTH       = 240,
    parameter integer HEIGHT      = 320,
    parameter integer WAIT_CYCLES = 1,
    parameter integer REPEAT      = 0
) (
    input  wire        clk,
    output wire        valid,
    output wire        dc,
    output wire [7:0]  data,
    input  wire        ready,
    output reg  [8:0]  x = 9'd0,
    output reg  [8:0]  y = 9'd0,
    input  wire [15:0] colour,
    output reg         frame_done = 1'b0
);
  // The steps of the setup script: {kind, byte}.
  localparam [1:0] COMMAND = 2'd0, DATA = 2'd1, WAIT = 2'd2, END = 2'd3;

  localparam integer LAST_X = WIDTH - 1;
  localparam integer LAST_Y = HEIGHT - 1;

  function [9:0] setup_step(input [4:0] index);
    case (index)
      5'd0:    setup_step = {WAIT, 8'h00};
      5'd1:    setup_step = {COMMAND, 8'h01};  // software reset
      5'd2:    setup_step = {WAIT, 8'h00};
      5'd3:    setup_step = {COMMAND, 8'h11};  // sleep out
      5'd4:    setup_step = {WAIT, 8'h00};
      5'd5:    setup_step = {COMMAND, 8'h3a};  // pixel format
      5'd6:    setup_step = {DATA, 8'h55};     // 16 bits for each pixel
      5'd7:    setup_step = {COMMAND, 8'h36};  // memory access control
      5'd8:    setup_step = {DATA, 8'h48};
      5'd9:    setup_step = {COMMAND, 8'h29};  // display on
      5'd10:   setup_step = {COMMAND, 8'h2a};  // column address set
      5'd11:   setup_step = {DATA, 8'h00};
      5'd12:   setup_step = {DATA, 8'h00};
      5'd13:   setup_step = {DATA, LAST_X[15:8]};
      5'd14:   setup_step = {DATA, LAST_X[7:0]};
      5'd15:   setup_step = {COMMAND, 8'h2b};  // page address set
      5'd16:   setup_step = {DATA, 8'h00};
      5'd17:   setup_step = {DATA, 8'h00};
      5'd18:   setup_step = {DATA, LAST_Y[15:8]};
      5'd19:   setup_step = {DATA, LAST_Y[7:0]};
      5'd20:   setup_step = {COMMAND, 8'h2c};  // memory write
      default: setup_step = {END, 8'h00};
    endcase
  endfunction

  // With REPEAT, each frame after the first starts at this step.
  localparam [4:0] MEMORY_WRITE_STEP = 5'd20;

  localparam [1:0] SETUP = 2'd0, HIGH_BYTE = 2'd1, LOW_BYTE = 2'd2, DONE = 2'd3;

  localparam integer WAIT_WIDTH = $clog2(WAIT_CYCLES + 1);
  localparam integer LAST_WAIT = WAIT_CYCLES - 1;

  reg [1:0] state = SETUP;
  reg [4:0] step = 5'd0;
  reg       waiting = 1'b0;
  reg [WAIT_WIDTH-1:0] wait_count = 0;

  wire [9:0] current   = setup_step(step);
  wire [1:0] kind      = current[9:8];
  wire       sends_setup = state == SETUP && (kind == COMMAND || kind == DATA);
  wire       sends_pixel = state == HIGH_BYTE || state == LOW_BYTE;

  assign valid = sends_setup || sends_pixel;
  assign dc    = sends_pixel || kind == DATA;
  assign data  = state == HIGH_BYTE ? colour[15:8]
               : state == LOW_BYTE  ? colour[7:0]
               : current[7:0];

  wire last_x = x == LAST_X[8:0];
  wire last_y = y == LAST_Y[8:0];

  always @(posedge clk) begin
    frame_done <= 1'b0;
    case (state)
      SETUP:     run_setup();
      HIGH_BYTE: if (ready) state <= LOW_BYTE;
      LOW_BYTE:  if (ready) next_pixel();
      default:   ;
    endcase
  end

  task run_setup;
    case (kind)
      COMMAND, DATA: if (ready) step <= step + 5'd1;
      WAIT:          count_wait();
      default:       state <= HIGH_BYTE;
    endcase
  endtask

  task count_wait;
    if (!waiting) begin
      waiting    <= 1'b1;
      wait_count <= LAST_WAIT[WAIT_WIDTH-1:0];
    end else if (wait_count == 0) begin
      waiting <= 1'b0;
      step    <= step + 5'd1;
    end else begin
      wait_count <= wait_count - 1'b1;
    end
  endtask

  task next_pixel;
    if (!last_x) begin
      x     <= x + 9'd1;
      state <= HIGH_BYTE;
    end else if (!last_y) begin
      x     <= 9'd0;
      y     <= y + 9'd1;
      state <= HIGH_BYTE;
    end else begin
      frame_done <= 1'b1;
      if (REPEAT != 0) begin
        x     <= 9'd0;
        y     <= 9'd0;
        step  <= MEMORY_WRITE_STEP;
        state <= SETUP;
      end else begin
        state <= DONE;
      end
    end
  endtask
endmodule
