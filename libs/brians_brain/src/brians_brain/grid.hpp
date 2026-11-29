#pragma once

// Brian's Brain on a torus of width x height cells (torus::Grid, with the 8
// neighbour positions of libs/torus).  In each generation:
//
// - an off cell turns on when exactly 2 of its neighbours are on, and
//   otherwise stays off,
// - an on cell becomes dying,
// - a dying cell becomes off.

#include <torus/grid.hpp>

#include <cstdint>

namespace brians_brain {

// The values are the 2-bit codes of the cells in the gateware memories.
enum class Cell : std::uint8_t {
  off = 0,
  on = 1,
  dying = 2,
};

// A grid of off cells at the start.
using Grid = torus::Grid<Cell>;

// The next generation of <grid>.
Grid step(const Grid& grid);

}  // namespace brians_brain
