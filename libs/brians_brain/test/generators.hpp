#pragma once

// RapidCheck generators for Brian's Brain grids.

#include <brians_brain/grid.hpp>

#include <rapidcheck.h>

#include <cstddef>
#include <ostream>
#include <utility>
#include <vector>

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
  return rc::gen::map(
      rc::gen::container<std::vector<Cell>>(width * height, std::move(cells)),
      [width, height](const std::vector<Cell>& values) {
        Grid grid{width, height};
        for (std::size_t y = 0; y < height; ++y) {
          for (std::size_t x = 0; x < width; ++x) {
            grid.set(x, y, values[y * width + x]);
          }
        }
        return grid;
      });
}

// A grid of 1 to 12 cells in each direction, each from <cells>.
inline rc::Gen<Grid> grid(rc::Gen<Cell> cells = cell()) {
  return rc::gen::mapcat(
      rc::gen::pair(rc::gen::inRange<std::size_t>(1, 13),
                    rc::gen::inRange<std::size_t>(1, 13)),
      [cells](const std::pair<std::size_t, std::size_t>& size) {
        return grid_of_size(size.first, size.second, cells);
      });
}

}  // namespace brians_brain::test
