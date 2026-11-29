#pragma once

// A RapidCheck generator for grids, and helpers for the laws of the torus.

#include <life/grid.hpp>

#include <rapidcheck.h>
#include <torus/test_generators.hpp>

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <utility>

namespace life {

// RapidCheck shows a counterexample grid as rows of '.' and '#'.
inline void showValue(const Grid& grid, std::ostream& out) {
  for (std::size_t y = 0; y < grid.height(); ++y) {
    out << '\n';
    for (std::size_t x = 0; x < grid.width(); ++x) {
      out << (grid.alive(x, y) ? '#' : '.');
    }
  }
}

}  // namespace life

namespace life::test {

inline rc::Gen<Grid> grid_of_size(std::size_t width, std::size_t height) {
  return rc::gen::map(
      torus::test::grid_of_size(width, height, rc::gen::arbitrary<bool>()),
      [](torus::Grid<bool> cells) { return Grid{std::move(cells)}; });
}

// A grid of 1 to 12 cells in each direction.
inline rc::Gen<Grid> grid() {
  return rc::gen::map(torus::test::grid(rc::gen::arbitrary<bool>()),
                      [](torus::Grid<bool> cells) {
                        return Grid{std::move(cells)};
                      });
}

// A rule of the B/S family: any set of counts for a birth and for survival.
inline rc::Gen<Rule> rule() {
  const auto mask = rc::gen::inRange<std::uint16_t>(0, 512);
  return rc::gen::build<Rule>(rc::gen::set(&Rule::birth, mask),
                              rc::gen::set(&Rule::survive, mask));
}

// <grid> moved <dx> cells to the right and <dy> cells down, on the torus.
inline Grid shifted(const Grid& grid, std::size_t dx, std::size_t dy) {
  return Grid{torus::shifted(grid.cells(), dx, dy)};
}

}  // namespace life::test
