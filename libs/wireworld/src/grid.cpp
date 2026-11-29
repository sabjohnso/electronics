#include <wireworld/grid.hpp>

#include <cstddef>

namespace wireworld {

namespace {

bool is_head(Cell cell) { return cell == Cell::head; }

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

Grid step(const Grid& grid) { return torus::step(grid, is_head, next_state); }

}  // namespace wireworld
