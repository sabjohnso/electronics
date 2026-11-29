#include "generators.hpp"

#include <brians_brain/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <initializer_list>
#include <string_view>

namespace {

// A grid from rows of '.' (off), 'O' (on) and 'd' (dying).
brians_brain::Grid grid_of(std::initializer_list<std::string_view> rows) {
  brians_brain::Grid grid{rows.begin()->size(), rows.size()};
  std::size_t y = 0;
  for (std::string_view row : rows) {
    for (std::size_t x = 0; x < row.size(); ++x) {
      grid.set(x, y,
               row[x] == 'O'   ? brians_brain::Cell::on
               : row[x] == 'd' ? brians_brain::Cell::dying
                               : brians_brain::Cell::off);
    }
    ++y;
  }
  return grid;
}

brians_brain::Grid transposed(const brians_brain::Grid& grid) {
  brians_brain::Grid result{grid.height(), grid.width()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set(y, x, grid.at(x, y));
    }
  }
  return result;
}

}  // namespace

TEST_CASE("a shift of the torus commutes with step") {
  rc::prop("step(shift(g)) == shift(step(g))", [] {
    const brians_brain::Grid grid = *brians_brain::test::grid();
    const auto dx = *rc::gen::inRange<std::size_t>(0, grid.width());
    const auto dy = *rc::gen::inRange<std::size_t>(0, grid.height());
    RC_ASSERT(brians_brain::step(brians_brain::test::shifted(grid, dx, dy)) ==
              brians_brain::test::shifted(brians_brain::step(grid), dx, dy));
  });
}

TEST_CASE("the transpose of a grid commutes with step") {
  rc::prop("step(transpose(g)) == transpose(step(g))", [] {
    const brians_brain::Grid grid = *brians_brain::test::grid();
    RC_ASSERT(brians_brain::step(transposed(grid)) ==
              transposed(brians_brain::step(grid)));
  });
}

TEST_CASE("an on cell becomes dying and a dying cell becomes off") {
  rc::prop("on -> dying, dying -> off", [] {
    const brians_brain::Grid grid = *brians_brain::test::grid();
    const brians_brain::Grid next = brians_brain::step(grid);
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        if (grid.at(x, y) == brians_brain::Cell::on) {
          RC_ASSERT(next.at(x, y) == brians_brain::Cell::dying);
        }
        if (grid.at(x, y) == brians_brain::Cell::dying) {
          RC_ASSERT(next.at(x, y) == brians_brain::Cell::off);
        }
      }
    }
  });
}

TEST_CASE("a grid with no on cells is all off after one generation") {
  rc::prop("step(g) == off", [] {
    const brians_brain::Grid grid = *brians_brain::test::grid(
        rc::gen::element(brians_brain::Cell::off, brians_brain::Cell::dying));
    const brians_brain::Grid all_off{grid.width(), grid.height()};
    RC_ASSERT(brians_brain::step(grid) == all_off);
  });
}

TEST_CASE("an off cell with 2 on neighbours turns on") {
  REQUIRE(brians_brain::step(grid_of({
              ".....",
              ".O.O.",
              ".....",
              ".....",
          })) == grid_of({
                     "..O..",
                     ".dOd.",
                     "..O..",
                     ".....",
                 }));
}

TEST_CASE("an off cell with 3 on neighbours stays off") {
  // The cells above and below the middle of the row have 3 on neighbours.
  const brians_brain::Grid next = brians_brain::step(grid_of({
      ".....",
      ".OOO.",
      ".....",
      ".....",
      ".....",
  }));
  REQUIRE(next.at(2, 0) == brians_brain::Cell::off);
  REQUIRE(next.at(2, 2) == brians_brain::Cell::off);
}

TEST_CASE("two on cells with two dying cells behind them move one cell") {
  const brians_brain::Grid glider = grid_of({
      "......",
      "......",
      "..OO..",
      "..dd..",
      "......",
      "......",
  });
  // One row up in each generation: 5 rows down on the torus of 6 rows.
  REQUIRE(brians_brain::step(glider) ==
          brians_brain::test::shifted(glider, 0, 5));
}
