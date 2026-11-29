#pragma once

// A grid of width x height cells on a torus, and one generation of a
// cellular automaton on it.
//
// The neighbours of the cell (x, y) are the 8 positions
// ((x + dx) mod width, (y + dy) mod height) for dx, dy in {-1, 0, 1}, not
// both 0.  On a torus with a width or a height below 3, one cell fills more
// than one of these positions, and it counts once for each.

#include <cstddef>
#include <vector>

namespace torus {

template <typename Cell>
class Grid {
 public:
  // A grid with <fill> in each cell.  The width and the height are at
  // least 1.
  Grid(std::size_t width, std::size_t height, Cell fill = Cell{})
      : width_{width}, height_{height}, cells_(width * height, fill) {}

  std::size_t width() const { return width_; }
  std::size_t height() const { return height_; }

  Cell at(std::size_t x, std::size_t y) const {
    return cells_[y * width_ + x];
  }

  void set(std::size_t x, std::size_t y, Cell cell) {
    cells_[y * width_ + x] = cell;
  }

  friend bool operator==(const Grid&, const Grid&) = default;

 private:
  std::size_t width_;
  std::size_t height_;
  std::vector<Cell> cells_;  // row by row from the top
};

// <grid> moved <dx> cells to the right and <dy> cells down, around the
// torus.
template <typename Cell>
Grid<Cell> shifted(const Grid<Cell>& grid, std::size_t dx, std::size_t dy) {
  Grid<Cell> result{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set((x + dx) % grid.width(), (y + dy) % grid.height(),
                 grid.at(x, y));
    }
  }
  return result;
}

// <grid> with the rows as columns: the cell (x, y) moves to (y, x).
template <typename Cell>
Grid<Cell> transposed(const Grid<Cell>& grid) {
  Grid<Cell> result{grid.height(), grid.width()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set(y, x, grid.at(x, y));
    }
  }
  return result;
}

// The number of the 8 neighbour positions of (x, y) whose cell satisfies
// <counted>.
template <typename Cell, typename Predicate>
std::size_t count_neighbours(const Grid<Cell>& grid, std::size_t x,
                             std::size_t y, Predicate counted) {
  const std::size_t width = grid.width();
  const std::size_t height = grid.height();
  std::size_t count = 0;
  for (std::size_t dy = 0; dy < 3; ++dy) {
    for (std::size_t dx = 0; dx < 3; ++dx) {
      if (dx == 1 && dy == 1) {
        continue;
      }
      // + width - 1 is a step of -1 that stays positive.
      const std::size_t nx = (x + dx + width - 1) % width;
      const std::size_t ny = (y + dy + height - 1) % height;
      count += counted(grid.at(nx, ny)) ? 1 : 0;
    }
  }
  return count;
}

// The next generation of <grid>: each cell becomes next(cell, n), where n
// is the number of its neighbours that satisfy <counted>.
template <typename Cell, typename Predicate, typename Rule>
Grid<Cell> step(const Grid<Cell>& grid, Predicate counted, Rule next) {
  Grid<Cell> result{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set(x, y,
                 next(grid.at(x, y), count_neighbours(grid, x, y, counted)));
    }
  }
  return result;
}

}  // namespace torus
