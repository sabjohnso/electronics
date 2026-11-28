// Writes a table of register values to a bus with chip select <cs>, data
// enable <den>, a 4-bit <address> and a byte of <data>, such as the LED
// control bus of the iCE40 SB_LEDDA_IP.  Each write is one rising edge of
// <clk> with <cs> and <den> high.
//
// The table is outside this module: <index> selects an entry, and the
// table gives it in the same clock cycle on <entry_valid>, <entry_address>
// and <entry_data>.  The writer writes entry 0, entry 1 and so on, until
// an entry is not valid or until it has written 16 entries.  Then <done>
// goes high and stays high, and the writer writes nothing more.
module bus_writer (
    input  wire       clk,
    output reg  [3:0] index = 4'd0,
    input  wire       entry_valid,
    input  wire [3:0] entry_address,
    input  wire [7:0] entry_data,
    output wire       cs,
    output wire       den,
    output wire [3:0] address,
    output wire [7:0] data,
    output reg        done = 1'b0
);
  wire writing = !done && entry_valid;

  assign cs      = writing;
  assign den     = writing;
  assign address = entry_address;
  assign data    = entry_data;

  always @(posedge clk) begin
    if (!done) begin
      if (!entry_valid || index == 4'd15) done <= 1'b1;
      if (entry_valid) index <= index + 4'd1;
    end
  end
endmodule
