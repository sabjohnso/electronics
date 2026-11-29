#pragma once

// RapidCheck generators for Wireworld grids, and a helper for the laws of
// the torus.

#include <wireworld/grid.hpp>
#include <wireworld/text.hpp>

#include <rapidcheck.h>

#include <cstddef>
#include <ostream>
#include <utility>
#include <vector>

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

// A grid with no electrons: only empty cells and conductors.
inline rc::Gen<Grid> grid_without_electrons() {
  return grid(rc::gen::element(Cell::empty, Cell::conductor));
}

// <grid> moved <dx> cells to the right and <dy> cells down, on the torus.
inline Grid shifted(const Grid& grid, std::size_t dx, std::size_t dy) {
  Grid result{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set((x + dx) % grid.width(), (y + dy) % grid.height(),
                 grid.at(x, y));
    }
  }
  return result;
}

}  // namespace wireworld::test
