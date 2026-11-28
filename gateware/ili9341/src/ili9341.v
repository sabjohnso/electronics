// The byte stream that sets up an ILI9341 display controller and then
// fills the display memory, for a WIDTH x HEIGHT display (each at most
// 512).  Connect <valid>, <dc>, <data> and <ready> to spi_tx.
//
// The stream starts with a wait (power on), then the software reset, a
// wait, the sleep out command and a wait.  Each wait is WAIT_CYCLES clock
// cycles from the acceptance of the previous byte.  The data sheet requires
// 120 ms after the reset and after the sleep out.  Then come the pixel
// format (16 bits), the memory access control and the display on command.
//
// Then window_writer sends each frame: the address window of the full
// display, the memory write command, and two bytes for each pixel, high
// byte first, in rows from the top and from the left.  <x> and <y> give the
// position of the pixel.  The pixel source gives its red-green-blue (RGB)
// 5-6-5 <colour> in the same clock cycle.
//
// After the last pixel of a frame, <frame_done> is high for one clock
// cycle.  With REPEAT = 0, the stream then ends.  With REPEAT = 1, it sends
// the next frame, again for each frame.  A pixel source can change its
// pattern at <frame_done>, so that a frame never shows two patterns.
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
    output wire [8:0]  x,
    output wire [8:0]  y,
    input  wire [15:0] colour,
    output wire        frame_done
);
  // The steps of the setup script: {kind, byte}.
  localparam [1:0] COMMAND = 2'd0, DATA = 2'd1, WAIT = 2'd2, END = 2'd3;

  localparam integer LAST_X_VALUE = WIDTH - 1;
  localparam integer LAST_Y_VALUE = HEIGHT - 1;
  localparam [8:0] LAST_X = LAST_X_VALUE[8:0];
  localparam [8:0] LAST_Y = LAST_Y_VALUE[8:0];

  function [9:0] setup_step(input [3:0] index);
    case (index)
      4'd0:    setup_step = {WAIT, 8'h00};
      4'd1:    setup_step = {COMMAND, 8'h01};  // software reset
      4'd2:    setup_step = {WAIT, 8'h00};
      4'd3:    setup_step = {COMMAND, 8'h11};  // sleep out
      4'd4:    setup_step = {WAIT, 8'h00};
      4'd5:    setup_step = {COMMAND, 8'h3a};  // pixel format
      4'd6:    setup_step = {DATA, 8'h55};     // 16 bits for each pixel
      4'd7:    setup_step = {COMMAND, 8'h36};  // memory access control
      4'd8:    setup_step = {DATA, 8'h48};
      4'd9:    setup_step = {COMMAND, 8'h29};  // display on
      default: setup_step = {END, 8'h00};
    endcase
  endfunction

  localparam [1:0] SETUP = 2'd0, FRAME = 2'd1, DONE = 2'd2;

  localparam integer WAIT_WIDTH = $clog2(WAIT_CYCLES + 1);
  localparam integer LAST_WAIT = WAIT_CYCLES - 1;

  reg [1:0] state = SETUP;
  reg [3:0] step = 4'd0;
  reg       waiting = 1'b0;
  reg [WAIT_WIDTH-1:0] wait_count = 0;
  reg       start_frame = 1'b0;

  wire [9:0] current     = setup_step(step);
  wire [1:0] kind        = current[9:8];
  wire       sends_setup = state == SETUP && (kind == COMMAND || kind == DATA);
  wire       in_frame    = state == FRAME;

  wire       frame_valid;
  wire       frame_dc;
  wire [7:0] frame_data;

  window_writer frame (
      .clk(clk),
      .start(start_frame),
      .x0(9'd0),
      .x1(LAST_X),
      .y0(9'd0),
      .y1(LAST_Y),
      .ready(ready && in_frame),
      .valid(frame_valid),
      .dc(frame_dc),
      .data(frame_data),
      .x(x),
      .y(y),
      .colour(colour),
      .done(frame_done)
  );

  assign valid = sends_setup || (in_frame && frame_valid);
  assign dc    = in_frame ? frame_dc : kind == DATA;
  assign data  = in_frame ? frame_data : current[7:0];

  always @(posedge clk) begin
    start_frame <= 1'b0;
    case (state)
      SETUP:   run_setup();
      FRAME:   if (frame_done) end_frame();
      default: ;
    endcase
  end

  task run_setup;
    case (kind)
      COMMAND, DATA: if (ready) step <= step + 4'd1;
      WAIT:          count_wait();
      default: begin
        start_frame <= 1'b1;
        state       <= FRAME;
      end
    endcase
  endtask

  task count_wait;
    if (!waiting) begin
      waiting    <= 1'b1;
      wait_count <= LAST_WAIT[WAIT_WIDTH-1:0];
    end else if (wait_count == 0) begin
      waiting <= 1'b0;
      step    <= step + 4'd1;
    end else begin
      wait_count <= wait_count - 1'b1;
    end
  endtask

  task end_frame;
    if (REPEAT != 0) begin
      start_frame <= 1'b1;
    end else begin
      state <= DONE;
    end
  endtask
endmodule
