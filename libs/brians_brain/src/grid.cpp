#include <brians_brain/grid.hpp>

namespace brians_brain {

Grid::Grid(std::size_t width, std::size_t height)
    : width_{width}, height_{height}, cells_(width * height, Cell::off) {}

Cell Grid::at(std::size_t x, std::size_t y) const {
  return cells_[y * width_ + x];
}

void Grid::set(std::size_t x, std::size_t y, Cell cell) {
  cells_[y * width_ + x] = cell;
}

namespace {

// The on cells at the 8 neighbour positions of (x, y) on the torus.
std::size_t on_neighbours(const Grid& grid, std::size_t x, std::size_t y) {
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
      count += grid.at(nx, ny) == Cell::on ? 1 : 0;
    }
  }
  return count;
}

Cell next_state(Cell cell, std::size_t on) {
  switch (cell) {
    case Cell::on:
      return Cell::dying;
    case Cell::dying:
      return Cell::off;
    case Cell::off:
      break;
  }
  return on == 2 ? Cell::on : Cell::off;
}

}  // namespace

Grid step(const Grid& grid) {
  Grid next{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      next.set(x, y, next_state(grid.at(x, y), on_neighbours(grid, x, y)));
    }
  }
  return next;
}

}  // namespace brians_brain
