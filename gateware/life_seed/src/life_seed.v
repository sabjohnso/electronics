// Fills a grid of WIDTH x HEIGHT cells with a pseudo-random pattern: the
// start of the game of life.  A <start> pulse while the module is idle
// writes each cell once, at the addresses 0 to WIDTH * HEIGHT - 1, one cell
// in each clock cycle with <write_enable> high.  When the memory has the
// last cell, <done> is high for one clock cycle.
//
// A 16-bit Galois linear-feedback shift register (LFSR) with the
// polynomial x^16 + x^14 + x^13 + x^11 + 1 (period 65 535) starts at <seed>
// (not 0), which the module takes at <start>, and shifts once for each
// cell.  A cell is alive when the low 3 bits of
// the register are below 3: about 3 cells in 8.
module life_seed #(
    parameter integer WIDTH = 60,
    parameter integer HEIGHT = 80,
    parameter integer ADDR_WIDTH = $clog2(WIDTH * HEIGHT)
) (
    input  wire                  clk,
    input  wire [15:0]           seed,
    input  wire                  start,
    output reg                   done = 1'b0,
    output reg                   write_enable = 1'b0,
    output reg  [ADDR_WIDTH-1:0] write_addr = 0,
    output reg                   write_data = 1'b0
);
  localparam integer LAST_VALUE = WIDTH * HEIGHT - 1;
  localparam [ADDR_WIDTH-1:0] LAST = LAST_VALUE[ADDR_WIDTH-1:0];
  localparam [15:0] TAPS = 16'hb400;

  localparam [1:0] IDLE = 2'd0, WRITE = 2'd1, FINISH = 2'd2;

  reg [1:0]            state = IDLE;
  reg [15:0]           lfsr = 16'd1;
  reg [ADDR_WIDTH-1:0] address = 0;

  always @(posedge clk) begin
    done         <= 1'b0;
    write_enable <= 1'b0;
    case (state)
      IDLE: begin
        if (start) begin
          address <= 0;
          lfsr    <= seed;
          state   <= WRITE;
        end
      end
      WRITE: begin
        write_enable <= 1'b1;
        write_addr   <= address;
        write_data   <= lfsr[2:0] < 3'd3;
        lfsr         <= {1'b0, lfsr[15:1]} ^ (lfsr[0] ? TAPS : 16'd0);
        address      <= address + 1'b1;
        if (address == LAST) state <= FINISH;
      end
      // The memory writes the last cell at this clock edge.
      FINISH: begin
        done  <= 1'b1;
        state <= IDLE;
      end
      default: state <= IDLE;
    endcase
  end
endmodule
