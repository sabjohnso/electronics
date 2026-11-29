#pragma once

// RapidCheck generators for Brian's Brain grids.

#include <brians_brain/grid.hpp>

#include <rapidcheck.h>
#include <torus/test_generators.hpp>

#include <cstddef>
#include <ostream>
#include <utility>

namespace brians_brain {

// RapidCheck shows a counterexample grid as rows of '.' (off), 'O' (on)
// and 'd' (dying).
inline void showValue(const Grid& grid, std::ostream& out) {
  for (std::size_t y = 0; y < grid.height(); ++y) {
    out << '\n';
    for (std::size_t x = 0; x < grid.width(); ++x) {
      const Cell cell = grid.at(x, y);
      out << (cell == Cell::on ? 'O' : cell == Cell::dying ? 'd' : '.');
    }
  }
}

}  // namespace brians_brain

namespace brians_brain::test {

inline rc::Gen<Cell> cell() {
  return rc::gen::element(Cell::off, Cell::on, Cell::dying);
}

// A grid of <width> x <height> cells, each from <cells>.
inline rc::Gen<Grid> grid_of_size(std::size_t width, std::size_t height,
                                  rc::Gen<Cell> cells = cell()) {
  return torus::test::grid_of_size(width, height, std::move(cells));
}

// A grid of 1 to 12 cells in each direction, each from <cells>.
inline rc::Gen<Grid> grid(rc::Gen<Cell> cells = cell()) {
  return torus::test::grid(std::move(cells));
}

}  // namespace brians_brain::test
