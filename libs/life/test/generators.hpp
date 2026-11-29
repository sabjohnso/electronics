#pragma once

// A RapidCheck generator for grids, and helpers for the laws of the torus.

#include <life/grid.hpp>

#include <rapidcheck.h>

#include <cstddef>
#include <cstdint>
#include <ostream>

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
      rc::gen::container<std::vector<bool>>(width * height,
                                            rc::gen::arbitrary<bool>()),
      [width, height](const std::vector<bool>& cells) {
        Grid grid{width, height};
        for (std::size_t y = 0; y < height; ++y) {
          for (std::size_t x = 0; x < width; ++x) {
            grid.set(x, y, cells[y * width + x]);
          }
        }
        return grid;
      });
}

// A grid of 1 to 12 cells in each direction.
inline rc::Gen<Grid> grid() {
  return rc::gen::mapcat(
      rc::gen::pair(rc::gen::inRange<std::size_t>(1, 13),
                    rc::gen::inRange<std::size_t>(1, 13)),
      [](const std::pair<std::size_t, std::size_t>& size) {
        return grid_of_size(size.first, size.second);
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
  Grid result{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set((x + dx) % grid.width(), (y + dy) % grid.height(),
                 grid.alive(x, y));
    }
  }
  return result;
}

}  // namespace life::test
