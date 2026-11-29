#include <wireworld/grid.hpp>
#include <wireworld/rom.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string>

TEST_CASE("verilog_rom gives a memory with the code of each cell, row by row") {
  wireworld::Grid grid{3, 1};
  grid.set(0, 0, wireworld::Cell::conductor);
  grid.set(2, 0, wireworld::Cell::head);
  const std::string expected =
      "// The start grid of Wireworld, 3 x 1 cells, row by row (made by\n"
      "// wireworld-rom; do not edit).  <data> is the 2-bit code of the cell\n"
      "// at <addr>, one clock cycle later.\n"
      "module start_grid (\n"
      "    input  wire clk,\n"
      "    input  wire [1:0] addr,\n"
      "    output reg  [1:0] data = 2'd0\n"
      ");\n"
      "  reg [1:0] cells [0:2];\n"
      "\n"
      "  initial begin\n"
      "    cells[0] = 2'd3;\n"
      "    cells[1] = 2'd0;\n"
      "    cells[2] = 2'd1;\n"
      "  end\n"
      "\n"
      "  always @(posedge clk) data <= cells[addr];\n"
      "endmodule\n";
  REQUIRE(wireworld::verilog_rom(grid, "start_grid") == expected);
}

TEST_CASE("the address of verilog_rom has the bits for the last address") {
  REQUIRE(wireworld::verilog_rom(wireworld::Grid{1, 1}, "m").find(
              "input  wire [0:0] addr") != std::string::npos);
  REQUIRE(wireworld::verilog_rom(wireworld::Grid{60, 80}, "m").find(
              "input  wire [12:0] addr") != std::string::npos);
}
