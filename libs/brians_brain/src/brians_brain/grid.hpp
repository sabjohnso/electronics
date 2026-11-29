#pragma once

// Brian's Brain on a torus of width x height cells.
//
// The neighbours of the cell (x, y) are the 8 positions
// ((x + dx) mod width, (y + dy) mod height) for dx, dy in {-1, 0, 1}, not
// both 0, as in libs/life.  In each generation:
//
// - an off cell turns on when exactly 2 of its neighbours are on, and
//   otherwise stays off,
// - an on cell becomes dying,
// - a dying cell becomes off.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace brians_brain {

// The values are the 2-bit codes of the cells in the gateware memories.
enum class Cell : std::uint8_t {
  off = 0,
  on = 1,
  dying = 2,
};

class Grid {
 public:
  // A grid of off cells.  The width and the height are at least 1.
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

}  // namespace brians_brain
