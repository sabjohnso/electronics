#include <wireworld/rom.hpp>

#include <bit>
#include <cstddef>
#include <string>

namespace wireworld {

namespace {

std::size_t address_bits(std::size_t cells) {
  const std::size_t last = cells - 1;
  return last == 0 ? 1 : static_cast<std::size_t>(std::bit_width(last));
}

std::string header(const Grid& grid, std::string_view module_name) {
  const std::string size =
      std::to_string(grid.width()) + " x " + std::to_string(grid.height());
  const std::string last_bit =
      std::to_string(address_bits(grid.width() * grid.height()) - 1);
  return "// The start grid of Wireworld, " + size +
         " cells, row by row (made by\n"
         "// wireworld-rom; do not edit).  <data> is the 2-bit code of the "
         "cell\n"
         "// at <addr>, one clock cycle later.\n"
         "module " +
         std::string{module_name} +
         " (\n"
         "    input  wire clk,\n"
         "    input  wire [" +
         last_bit +
         ":0] addr,\n"
         "    output reg  [1:0] data = 2'd0\n"
         ");\n";
}

std::string cell_values(const Grid& grid) {
  std::string text;
  std::size_t address = 0;
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      text += "    cells[" + std::to_string(address) + "] = 2'd" +
              std::to_string(static_cast<unsigned>(grid.at(x, y))) + ";\n";
      ++address;
    }
  }
  return text;
}

}  // namespace

std::string verilog_rom(const Grid& grid, std::string_view module_name) {
  const std::string last =
      std::to_string(grid.width() * grid.height() - 1);
  return header(grid, module_name) + "  reg [1:0] cells [0:" + last +
         "];\n"
         "\n"
         "  initial begin\n" +
         cell_values(grid) +
         "  end\n"
         "\n"
         "  always @(posedge clk) data <= cells[addr];\n"
         "endmodule\n";
}

}  // namespace wireworld
