#pragma once

// A grid as a Verilog read-only memory, for the start grid of the gateware.

#include <wireworld/grid.hpp>

#include <string>
#include <string_view>

namespace wireworld {

// The Verilog text of the module <module_name> with the ports clk,
// addr and data.  At each clock edge, <data> takes the 2-bit code
// (wireworld::Cell) of the cell at <addr>, y * width + x.  <addr> has the
// bits of the last address, and at least 1.
std::string verilog_rom(const Grid& grid, std::string_view module_name);

}  // namespace wireworld
