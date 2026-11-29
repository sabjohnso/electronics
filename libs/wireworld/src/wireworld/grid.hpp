#pragma once

// Wireworld on a torus of width x height cells (torus::Grid, with the 8
// neighbour positions of libs/torus).  In each generation:
//
// - an empty cell stays empty,
// - an electron head becomes an electron tail,
// - an electron tail becomes a conductor,
// - a conductor becomes an electron head when exactly 1 or 2 of its
//   neighbours are electron heads, and otherwise stays a conductor.

#include <torus/grid.hpp>

#include <cstdint>

namespace wireworld {

// The values are the 2-bit codes of the cells in the gateware memories.
enum class Cell : std::uint8_t {
  empty = 0,
  head = 1,
  tail = 2,
  conductor = 3,
};

// A grid of empty cells at the start.
using Grid = torus::Grid<Cell>;

// The next generation of <grid>.
Grid step(const Grid& grid);

}  // namespace wireworld
