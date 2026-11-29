#include <wireworld/grid.hpp>

namespace wireworld {

Grid::Grid(std::size_t width, std::size_t height)
    : width_{width}, height_{height}, cells_(width * height, Cell::empty) {}

Cell Grid::at(std::size_t x, std::size_t y) const {
  return cells_[y * width_ + x];
}

void Grid::set(std::size_t x, std::size_t y, Cell cell) {
  cells_[y * width_ + x] = cell;
}

namespace {

// The electron heads at the 8 neighbour positions of (x, y) on the torus.
std::size_t head_neighbours(const Grid& grid, std::size_t x, std::size_t y) {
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
      count += grid.at(nx, ny) == Cell::head ? 1 : 0;
    }
  }
  return count;
}

Cell next_state(Cell cell, std::size_t heads) {
  switch (cell) {
    case Cell::head:
      return Cell::tail;
    case Cell::tail:
      return Cell::conductor;
    case Cell::conductor:
      return heads == 1 || heads == 2 ? Cell::head : Cell::conductor;
    case Cell::empty:
      break;
  }
  return Cell::empty;
}

}  // namespace

Grid step(const Grid& grid) {
  Grid next{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      next.set(x, y, next_state(grid.at(x, y), head_neighbours(grid, x, y)));
    }
  }
  return next;
}

}  // namespace wireworld
