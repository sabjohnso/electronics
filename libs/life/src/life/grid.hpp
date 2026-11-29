#pragma once

// Conway's game of life on a torus of width x height cells.
//
// The neighbours of the cell (x, y) are the 8 positions
// ((x + dx) mod width, (y + dy) mod height) for dx, dy in {-1, 0, 1}, not
// both 0.  On a torus with a width or a height below 3, one cell fills more
// than one of these positions, and it counts once for each.
//
// A rule of the B/S family gives the next state from the count of live
// neighbours: a dead cell becomes alive when the count is in the birth set,
// and a live cell stays alive when the count is in the survival set.  Each
// other cell is dead in the next generation.  Conway's game of life is
// B3/S23.

#include <cstddef>
#include <cstdint>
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

// Bit n of each mask is set when n is in the set (n from 0 to 8).
struct Rule {
  std::uint16_t birth;
  std::uint16_t survive;
};

inline constexpr Rule conway{1U << 3, (1U << 2) | (1U << 3)};  // B3/S23
inline constexpr Rule seeds{1U << 2, 0};                       // B2/S
// B3678/S34678
inline constexpr Rule day_and_night{
    (1U << 3) | (1U << 6) | (1U << 7) | (1U << 8),
    (1U << 3) | (1U << 4) | (1U << 6) | (1U << 7) | (1U << 8)};
// B1357/S1357
inline constexpr Rule replicator{
    (1U << 1) | (1U << 3) | (1U << 5) | (1U << 7),
    (1U << 1) | (1U << 3) | (1U << 5) | (1U << 7)};

// The next generation of <grid> under <rule>.
Grid step(const Grid& grid, Rule rule);

// The next generation of <grid> in Conway's game of life.
Grid step(const Grid& grid);

}  // namespace life
