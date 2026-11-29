// wireworld-rom <circuit.txt> <rom.v>: writes the grid of <circuit.txt>
// (the text form of libs/wireworld) as the Verilog read-only memory
// start_circuit.

#include <wireworld/rom.hpp>
#include <wireworld/text.hpp>

#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "usage: wireworld-rom <circuit.txt> <rom.v>\n";
    return 2;
  }
  std::ifstream input{argv[1]};
  std::stringstream text;
  text << input.rdbuf();
  const std::optional<wireworld::Grid> grid = wireworld::parse(text.str());
  if (!input || !grid) {
    std::cerr << "wireworld-rom: " << argv[1] << " is not a grid\n";
    return 1;
  }
  std::ofstream output{argv[2]};
  output << wireworld::verilog_rom(*grid, "start_circuit");
  if (!output) {
    std::cerr << "wireworld-rom: cannot write " << argv[2] << '\n';
    return 1;
  }
  return 0;
}
