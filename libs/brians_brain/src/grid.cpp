#include <brians_brain/grid.hpp>

#include <cstddef>

namespace brians_brain {

namespace {

bool is_on(Cell cell) { return cell == Cell::on; }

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

Grid step(const Grid& grid) { return torus::step(grid, is_on, next_state); }

}  // namespace brians_brain
