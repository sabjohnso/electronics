// Copies CELLS words of BITS bits from a read-only memory into a grid
// memory.  A <start> pulse while the module is idle reads the addresses 0
// to CELLS - 1 at <rom_addr>.  The memory gives each word on <rom_data> one
// clock cycle after its address.  The module writes each word to the same
// address with <write_enable> high for one clock cycle, one word in each 3
// clock cycles.  When the grid memory has the last word, <done> is high for
// one clock cycle.
module rom_loader #(
    parameter integer CELLS = 4800,
    parameter integer BITS = 2,
    parameter integer ADDR_WIDTH = $clog2(CELLS)
) (
    input  wire                  clk,
    input  wire                  start,
    output reg                   done = 1'b0,
    output reg  [ADDR_WIDTH-1:0] rom_addr = 0,
    input  wire [BITS-1:0]       rom_data,
    output reg                   write_enable = 1'b0,
    output reg  [ADDR_WIDTH-1:0] write_addr = 0,
    output reg  [BITS-1:0]       write_data = {BITS{1'b0}}
);
  localparam integer LAST_VALUE = CELLS - 1;
  localparam [ADDR_WIDTH-1:0] LAST = LAST_VALUE[ADDR_WIDTH-1:0];

  localparam [1:0] IDLE = 2'd0, WAIT = 2'd1, WRITE = 2'd2, FINISH = 2'd3;

  reg [1:0] state = IDLE;

  always @(posedge clk) begin
    done         <= 1'b0;
    write_enable <= 1'b0;
    case (state)
      IDLE: begin
        if (start) begin
          rom_addr <= 0;
          state    <= WAIT;
        end
      end
      // The memory reads <rom_addr> at this clock edge.
      WAIT: state <= WRITE;
      WRITE: begin
        write_enable <= 1'b1;
        write_addr   <= rom_addr;
        write_data   <= rom_data;
        if (rom_addr != LAST) begin
          rom_addr <= rom_addr + 1'b1;
          state    <= WAIT;
        end else begin
          state <= FINISH;
        end
      end
      // The grid memory writes the last word at this clock edge.
      default: begin  // FINISH
        done  <= 1'b1;
        state <= IDLE;
      end
    endcase
  end
endmodule
