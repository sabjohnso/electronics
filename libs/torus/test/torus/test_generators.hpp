#pragma once

// RapidCheck generators for torus grids of any cell type.

#include <torus/grid.hpp>

#include <rapidcheck.h>

#include <cstddef>
#include <utility>
#include <vector>

namespace torus::test {

// A grid of <width> x <height> cells, each from <cells>.
template <typename Cell>
rc::Gen<Grid<Cell>> grid_of_size(std::size_t width, std::size_t height,
                                 rc::Gen<Cell> cells) {
  return rc::gen::map(
      rc::gen::container<std::vector<Cell>>(width * height, std::move(cells)),
      [width, height](const std::vector<Cell>& values) {
        Grid<Cell> grid{width, height};
        for (std::size_t y = 0; y < height; ++y) {
          for (std::size_t x = 0; x < width; ++x) {
            grid.set(x, y, values[y * width + x]);
          }
        }
        return grid;
      });
}

// A grid of 1 to 12 cells in each direction, each from <cells>.
template <typename Cell>
rc::Gen<Grid<Cell>> grid(rc::Gen<Cell> cells) {
  return rc::gen::mapcat(
      rc::gen::pair(rc::gen::inRange<std::size_t>(1, 13),
                    rc::gen::inRange<std::size_t>(1, 13)),
      [cells](const std::pair<std::size_t, std::size_t>& size) {
        return grid_of_size(size.first, size.second, cells);
      });
}

}  // namespace torus::test
