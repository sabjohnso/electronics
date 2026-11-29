#include <torus/grid.hpp>
#include <torus/test_generators.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace {

// The cells of the tests: 4 states, as the 2-bit codes of the gateware.
using Cell = std::uint8_t;
using Grid = torus::Grid<Cell>;

// A grid of 1 to 12 cells in each direction, with cells from 0 to 3.
rc::Gen<Grid> grid() { return torus::test::grid(rc::gen::inRange<Cell>(0, 4)); }

// A rule as a table: the next state of each state for each count.
using Table = std::array<std::array<Cell, 9>, 4>;

rc::Gen<Table> table() {
  return rc::gen::container<Table>(
      rc::gen::container<std::array<Cell, 9>>(rc::gen::inRange<Cell>(0, 4)));
}

}  // namespace

TEST_CASE("the grid generator gives 1 to 12 cells in each direction") {
  rc::prop("1 <= width, height <= 12, cells from the cell generator", [] {
    const Grid grid = *::grid();
    RC_ASSERT(grid.width() >= 1U);
    RC_ASSERT(grid.width() <= 12U);
    RC_ASSERT(grid.height() >= 1U);
    RC_ASSERT(grid.height() <= 12U);
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        RC_ASSERT(grid.at(x, y) < 4);
      }
    }
  });
}

TEST_CASE("grid_of_size gives a grid of that size") {
  rc::prop("size(grid_of_size(w, h)) == (w, h)", [] {
    const auto width = *rc::gen::inRange<std::size_t>(1, 20);
    const auto height = *rc::gen::inRange<std::size_t>(1, 20);
    const Grid grid = *torus::test::grid_of_size(
        width, height, rc::gen::inRange<Cell>(0, 4));
    RC_ASSERT(grid.width() == width);
    RC_ASSERT(grid.height() == height);
  });
}

TEST_CASE("a cell keeps the value that set gives it") {
  rc::prop("at(set(g, c, v), c) == v", [] {
    Grid grid = *::grid();
    const auto x = *rc::gen::inRange<std::size_t>(0, grid.width());
    const auto y = *rc::gen::inRange<std::size_t>(0, grid.height());
    const auto value = *rc::gen::inRange<Cell>(0, 4);
    grid.set(x, y, value);
    RC_ASSERT(grid.at(x, y) == value);
  });
}

TEST_CASE("a new grid has the fill value in each cell") {
  const Grid grid{3, 2, Cell{2}};
  for (std::size_t y = 0; y < 2; ++y) {
    for (std::size_t x = 0; x < 3; ++x) {
      REQUIRE(grid.at(x, y) == 2);
    }
  }
  REQUIRE(Grid{3, 2} == Grid{3, 2, Cell{}});
}

TEST_CASE("each cell has 8 neighbour positions") {
  rc::prop("count(g, c, always) == 8", [] {
    const Grid grid = *::grid();
    const auto x = *rc::gen::inRange<std::size_t>(0, grid.width());
    const auto y = *rc::gen::inRange<std::size_t>(0, grid.height());
    RC_ASSERT(torus::count_neighbours(grid, x, y, [](Cell) { return true; }) ==
              8U);
  });
}

TEST_CASE("each counted cell is a neighbour of 8 positions") {
  rc::prop("sum of counts == 8 * counted cells", [] {
    const Grid grid = *::grid();
    const auto value = *rc::gen::inRange<Cell>(0, 4);
    const auto counted = [value](Cell cell) { return cell == value; };
    std::size_t sum = 0;
    std::size_t cells = 0;
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        sum += torus::count_neighbours(grid, x, y, counted);
        cells += counted(grid.at(x, y)) ? 1 : 0;
      }
    }
    RC_ASSERT(sum == 8 * cells);
  });
}

TEST_CASE("a shift moves each cell by the offsets, around the torus") {
  rc::prop("shifted(g, dx, dy)(x + dx, y + dy) == g(x, y)", [] {
    const Grid grid = *::grid();
    const auto dx = *rc::gen::inRange<std::size_t>(0, 30);
    const auto dy = *rc::gen::inRange<std::size_t>(0, 30);
    const Grid result = torus::shifted(grid, dx, dy);
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        RC_ASSERT(result.at((x + dx) % grid.width(),
                            (y + dy) % grid.height()) == grid.at(x, y));
      }
    }
  });
}

TEST_CASE("two shifts are one shift by the sums of the offsets") {
  rc::prop("shifted(shifted(g, a, b), c, d) == shifted(g, a + c, b + d)", [] {
    const Grid grid = *::grid();
    const auto a = *rc::gen::inRange<std::size_t>(0, 30);
    const auto b = *rc::gen::inRange<std::size_t>(0, 30);
    const auto c = *rc::gen::inRange<std::size_t>(0, 30);
    const auto d = *rc::gen::inRange<std::size_t>(0, 30);
    RC_ASSERT(torus::shifted(torus::shifted(grid, a, b), c, d) ==
              torus::shifted(grid, a + c, b + d));
  });
}

TEST_CASE("the transpose swaps the coordinates and is its own inverse") {
  rc::prop("transposed(g)(y, x) == g(x, y), transposed^2 == id", [] {
    const Grid grid = *::grid();
    const Grid result = torus::transposed(grid);
    RC_ASSERT(result.width() == grid.height());
    RC_ASSERT(result.height() == grid.width());
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        RC_ASSERT(result.at(y, x) == grid.at(x, y));
      }
    }
    RC_ASSERT(torus::transposed(result) == grid);
  });
}

TEST_CASE("a shift of the torus commutes with step, for each rule") {
  rc::prop("step(shift(g)) == shift(step(g))", [] {
    const Grid grid = *::grid();
    const Table rule = *table();
    const auto value = *rc::gen::inRange<Cell>(0, 4);
    const auto dx = *rc::gen::inRange<std::size_t>(0, grid.width());
    const auto dy = *rc::gen::inRange<std::size_t>(0, grid.height());
    const auto counted = [value](Cell cell) { return cell == value; };
    const auto next = [&rule](Cell cell, std::size_t count) {
      return rule[cell][count];
    };
    RC_ASSERT(torus::step(torus::shifted(grid, dx, dy), counted, next) ==
              torus::shifted(torus::step(grid, counted, next), dx, dy));
  });
}

TEST_CASE("step gives each cell the next state of its rule") {
  rc::prop("step(g)(c) == next(g(c), count(g, c))", [] {
    const Grid grid = *::grid();
    const Table rule = *table();
    const auto counted = [](Cell cell) { return cell == 1; };
    const auto next = [&rule](Cell cell, std::size_t count) {
      return rule[cell][count];
    };
    const Grid result = torus::step(grid, counted, next);
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        RC_ASSERT(result.at(x, y) ==
                  next(grid.at(x, y),
                       torus::count_neighbours(grid, x, y, counted)));
      }
    }
  });
}

TEST_CASE("the neighbours of a corner cell wrap around the torus") {
  Grid grid{4, 3};
  grid.set(3, 2, 1);  // the opposite corner of (0, 0)
  grid.set(1, 1, 1);
  grid.set(2, 1, 1);  // not a neighbour of (0, 0)
  REQUIRE(torus::count_neighbours(grid, 0, 0, [](Cell c) { return c == 1; }) ==
          2U);
}
