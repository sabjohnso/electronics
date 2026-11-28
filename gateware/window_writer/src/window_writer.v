// The byte stream that writes one rectangle of an ILI9341 display: the
// columns <x0> to <x1> and the rows <y0> to <y1>.  Connect <valid>, <dc>,
// <data> and <ready> to spi_tx.
//
// A high <start> latches the window.  The stream then sends the column
// address set (0x2a), the page address set (0x2b) and the memory write
// command (0x2c).  Then it sends two bytes, high byte first, for each pixel
// of the window, in rows from the top and from the left.  <x> and <y> give
// the position of the pixel, and the pixel source gives its <colour> in the
// same clock cycle.  After the last pixel, <done> is high for one clock
// cycle.  The writer ignores <start> while it sends a window.
module window_writer (
    input  wire        clk,
    input  wire        start,
    input  wire [8:0]  x0,
    input  wire [8:0]  x1,
    input  wire [8:0]  y0,
    input  wire [8:0]  y1,
    input  wire        ready,
    output wire        valid,
    output wire        dc,
    output wire [7:0]  data,
    output reg  [8:0]  x = 9'd0,
    output reg  [8:0]  y = 9'd0,
    input  wire [15:0] colour,
    output reg         done = 1'b0
);
  localparam [1:0] IDLE = 2'd0, HEADER = 2'd1, HIGH_BYTE = 2'd2, LOW_BYTE = 2'd3;
  localparam [3:0] LAST_HEADER = 4'd10;

  reg [1:0] state = IDLE;
  reg [3:0] index = 4'd0;
  reg [8:0] first_x = 9'd0;
  reg [8:0] last_x = 9'd0;
  reg [8:0] first_y = 9'd0;
  reg [8:0] last_y = 9'd0;

  // {D/C, byte} of the address window and the memory write command.
  function [8:0] header_byte(input [3:0] i);
    case (i)
      4'd0:    header_byte = {1'b0, 8'h2a};
      4'd1:    header_byte = {1'b1, 7'd0, first_x[8]};
      4'd2:    header_byte = {1'b1, first_x[7:0]};
      4'd3:    header_byte = {1'b1, 7'd0, last_x[8]};
      4'd4:    header_byte = {1'b1, last_x[7:0]};
      4'd5:    header_byte = {1'b0, 8'h2b};
      4'd6:    header_byte = {1'b1, 7'd0, first_y[8]};
      4'd7:    header_byte = {1'b1, first_y[7:0]};
      4'd8:    header_byte = {1'b1, 7'd0, last_y[8]};
      4'd9:    header_byte = {1'b1, last_y[7:0]};
      default: header_byte = {1'b0, 8'h2c};
    endcase
  endfunction

  wire [8:0] header = header_byte(index);

  assign valid = state != IDLE;
  assign dc    = state == HEADER ? header[8] : 1'b1;
  assign data  = state == HEADER    ? header[7:0]
               : state == HIGH_BYTE ? colour[15:8]
               : colour[7:0];

  always @(posedge clk) begin
    done <= 1'b0;
    case (state)
      IDLE:
        if (start) begin
          first_x <= x0;
          last_x  <= x1;
          first_y <= y0;
          last_y  <= y1;
          index   <= 4'd0;
          state   <= HEADER;
        end
      HEADER:
        if (ready) begin
          if (index == LAST_HEADER) begin
            x     <= first_x;
            y     <= first_y;
            state <= HIGH_BYTE;
          end else begin
            index <= index + 4'd1;
          end
        end
      HIGH_BYTE:
        if (ready) state <= LOW_BYTE;
      default:  // LOW_BYTE
        if (ready) next_pixel();
    endcase
  end

  task next_pixel;
    if (x != last_x) begin
      x     <= x + 9'd1;
      state <= HIGH_BYTE;
    end else if (y != last_y) begin
      x     <= first_x;
      y     <= y + 9'd1;
      state <= HIGH_BYTE;
    end else begin
      done  <= 1'b1;
      state <= IDLE;
    end
  endtask
endmodule
