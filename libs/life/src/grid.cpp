#include <life/grid.hpp>

namespace life {

Grid::Grid(std::size_t width, std::size_t height)
    : width_{width}, height_{height}, cells_(width * height, false) {}

bool Grid::alive(std::size_t x, std::size_t y) const {
  return cells_[y * width_ + x];
}

void Grid::set(std::size_t x, std::size_t y, bool alive) {
  cells_[y * width_ + x] = alive;
}

namespace {

// The live cells at the 8 neighbour positions of (x, y) on the torus.
std::size_t live_neighbours(const Grid& grid, std::size_t x, std::size_t y) {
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
      count += grid.alive(nx, ny) ? 1 : 0;
    }
  }
  return count;
}

bool next_state(bool alive, std::size_t neighbours, Rule rule) {
  const std::uint16_t set = alive ? rule.survive : rule.birth;
  return ((set >> neighbours) & 1U) != 0;
}

}  // namespace

Grid step(const Grid& grid, Rule rule) {
  Grid next{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      next.set(x, y,
               next_state(grid.alive(x, y), live_neighbours(grid, x, y), rule));
    }
  }
  return next;
}

Grid step(const Grid& grid) { return step(grid, conway); }

}  // namespace life
