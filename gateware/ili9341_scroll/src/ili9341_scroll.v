// The byte stream that scrolls the picture of an ILI9341 display with the
// scroll hardware of the controller, after another source (ili9341) has
// written the picture.  Connect <valid>, <dc>, <data> and <ready> to
// spi_tx while <active> is high.
//
// A high <start> (for example frame_done of ili9341) makes <active> high
// for good.  The stream then sends the vertical scrolling definition
// (command 0x33): a top area of 0 lines, a scroll area of HEIGHT lines and
// a bottom area of 0 lines.  Then, after each wait of PERIOD_CYCLES clock
// cycles, it sends the vertical scrolling start address (command 0x37)
// with the next start line: 1, 2, 3 and so on, modulo HEIGHT.  Each step
// moves the picture up by one line.  The wait starts when the sink takes
// the last byte of the previous command.
module ili9341_scroll #(
    parameter integer HEIGHT        = 320,
    parameter integer PERIOD_CYCLES = 1
) (
    input  wire       clk,
    input  wire       start,
    input  wire       ready,
    output wire       valid,
    output wire       dc,
    output wire [7:0] data,
    output reg        active = 1'b0
);
  localparam [1:0] IDLE = 2'd0, DEFINE = 2'd1, WAIT = 2'd2, SCROLL = 2'd3;

  localparam integer LAST_LINE = HEIGHT - 1;
  localparam [15:0] AREA = HEIGHT[15:0];
  localparam integer WAIT_WIDTH = $clog2(PERIOD_CYCLES + 1);
  localparam integer LAST_WAIT = PERIOD_CYCLES - 1;

  reg [1:0]  state = IDLE;
  reg [2:0]  index = 3'd0;
  reg [15:0] line = 16'd0;
  reg [WAIT_WIDTH-1:0] wait_count = 0;

  // {D/C, byte} of the scroll area definition, byte <i>.
  function [8:0] define_byte(input [2:0] i);
    case (i)
      3'd0:    define_byte = {1'b0, 8'h33};
      3'd3:    define_byte = {1'b1, AREA[15:8]};
      3'd4:    define_byte = {1'b1, AREA[7:0]};
      default: define_byte = {1'b1, 8'h00};
    endcase
  endfunction

  // {D/C, byte} of the scroll start command, byte <i>.
  function [8:0] scroll_byte(input [2:0] i);
    case (i)
      3'd0:    scroll_byte = {1'b0, 8'h37};
      3'd1:    scroll_byte = {1'b1, line[15:8]};
      default: scroll_byte = {1'b1, line[7:0]};
    endcase
  endfunction

  wire [8:0] word = state == DEFINE ? define_byte(index) : scroll_byte(index);

  assign valid = state == DEFINE || state == SCROLL;
  assign dc    = word[8];
  assign data  = word[7:0];

  always @(posedge clk) begin
    case (state)
      IDLE:
        if (start) begin
          active <= 1'b1;
          index  <= 3'd0;
          state  <= DEFINE;
        end
      DEFINE:
        if (ready) begin
          if (index == 3'd6) begin
            begin_wait();
          end else begin
            index <= index + 3'd1;
          end
        end
      WAIT:
        if (wait_count == 0) begin
          line  <= line == LAST_LINE[15:0] ? 16'd0 : line + 16'd1;
          index <= 3'd0;
          state <= SCROLL;
        end else begin
          wait_count <= wait_count - 1'b1;
        end
      default:  // SCROLL
        if (ready) begin
          if (index == 3'd2) begin
            begin_wait();
          end else begin
            index <= index + 3'd1;
          end
        end
    endcase
  end

  task begin_wait;
    begin
      wait_count <= LAST_WAIT[WAIT_WIDTH-1:0];
      state      <= WAIT;
    end
  endtask
endmodule
