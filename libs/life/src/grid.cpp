#include <life/grid.hpp>

namespace life {

namespace {

bool is_alive(bool cell) { return cell; }

}  // namespace

Grid step(const Grid& grid, Rule rule) {
  const auto next_state = [rule](bool alive, std::size_t neighbours) {
    const std::uint16_t set = alive ? rule.survive : rule.birth;
    return ((set >> neighbours) & 1U) != 0;
  };
  return Grid{torus::step(grid.cells(), is_alive, next_state)};
}

Grid step(const Grid& grid) { return step(grid, conway); }

}  // namespace life
