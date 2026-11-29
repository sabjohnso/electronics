#pragma once

// Conway's game of life on a torus of width x height cells.
//
// The neighbours of the cell (x, y) are the 8 positions
// ((x + dx) mod width, (y + dy) mod height) for dx, dy in {-1, 0, 1}, not
// both 0.  On a torus with a width or a height below 3, one cell fills more
// than one of these positions, and it counts once for each.  A live cell
// with 2 or 3 live neighbours stays alive; a dead cell with 3 live
// neighbours becomes alive; each other cell is dead in the next generation.

#include <cstddef>
#include <vector>

namespace life {

class Grid {
 public:
  // A grid with no live cell.  The width and the height are at least 1.
  Grid(std::size_t width, std::size_t height);

  std::size_t width() const { return width_; }
  std::size_t height() const { return height_; }

  bool alive(std::size_t x, std::size_t y) const;
  void set(std::size_t x, std::size_t y, bool alive);

  friend bool operator==(const Grid&, const Grid&) = default;

 private:
  std::size_t width_;
  std::size_t height_;
  std::vector<bool> cells_;  // row by row from the top
};

// The next generation of <grid>.
Grid step(const Grid& grid);

}  // namespace life
