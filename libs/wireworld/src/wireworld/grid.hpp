#pragma once

// Wireworld on a torus of width x height cells.
//
// The neighbours of the cell (x, y) are the 8 positions
// ((x + dx) mod width, (y + dy) mod height) for dx, dy in {-1, 0, 1}, not
// both 0, as in libs/life.  In each generation:
//
// - an empty cell stays empty,
// - an electron head becomes an electron tail,
// - an electron tail becomes a conductor,
// - a conductor becomes an electron head when exactly 1 or 2 of its
//   neighbours are electron heads, and otherwise stays a conductor.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wireworld {

// The values are the 2-bit codes of the cells in the gateware memories.
enum class Cell : std::uint8_t {
  empty = 0,
  head = 1,
  tail = 2,
  conductor = 3,
};

class Grid {
 public:
  // A grid of empty cells.  The width and the height are at least 1.
  Grid(std::size_t width, std::size_t height);

  std::size_t width() const { return width_; }
  std::size_t height() const { return height_; }

  Cell at(std::size_t x, std::size_t y) const;
  void set(std::size_t x, std::size_t y, Cell cell);

  friend bool operator==(const Grid&, const Grid&) = default;

 private:
  std::size_t width_;
  std::size_t height_;
  std::vector<Cell> cells_;  // row by row from the top
};

// The next generation of <grid>.
Grid step(const Grid& grid);

}  // namespace wireworld
