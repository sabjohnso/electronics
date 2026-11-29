#pragma once

// RapidCheck generators for Wireworld grids.

#include <wireworld/grid.hpp>
#include <wireworld/text.hpp>

#include <rapidcheck.h>
#include <torus/test_generators.hpp>

#include <cstddef>
#include <ostream>
#include <utility>

namespace wireworld {

// RapidCheck shows a counterexample grid in the text form.
inline void showValue(const Grid& grid, std::ostream& out) {
  out << '\n' << print(grid);
}

}  // namespace wireworld

namespace wireworld::test {

inline rc::Gen<Cell> cell() {
  return rc::gen::element(Cell::empty, Cell::head, Cell::tail,
                          Cell::conductor);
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

// A grid with no electrons: only empty cells and conductors.
inline rc::Gen<Grid> grid_without_electrons() {
  return grid(rc::gen::element(Cell::empty, Cell::conductor));
}

}  // namespace wireworld::test
