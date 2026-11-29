#include "generators.hpp"

#include <life/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <initializer_list>
#include <string_view>

namespace {

// A grid from rows of '.' (dead) and '#' (alive).
life::Grid grid_of(std::initializer_list<std::string_view> rows) {
  life::Grid grid{rows.begin()->size(), rows.size()};
  std::size_t y = 0;
  for (std::string_view row : rows) {
    for (std::size_t x = 0; x < row.size(); ++x) {
      grid.set(x, y, row[x] == '#');
    }
    ++y;
  }
  return grid;
}

life::Grid steps(life::Grid grid, std::size_t count) {
  for (std::size_t generation = 0; generation < count; ++generation) {
    grid = life::step(grid);
  }
  return grid;
}

life::Grid transposed(const life::Grid& grid) {
  life::Grid result{grid.height(), grid.width()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set(y, x, grid.alive(x, y));
    }
  }
  return result;
}

// <grid> with each live cell dead and each dead cell alive.
life::Grid complemented(const life::Grid& grid) {
  life::Grid result{grid.width(), grid.height()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set(x, y, !grid.alive(x, y));
    }
  }
  return result;
}

// The cells that are alive in exactly one of <a> and <b>, two grids of the
// same size.
life::Grid exclusive_or(const life::Grid& a, const life::Grid& b) {
  life::Grid result{a.width(), a.height()};
  for (std::size_t y = 0; y < a.height(); ++y) {
    for (std::size_t x = 0; x < a.width(); ++x) {
      result.set(x, y, a.alive(x, y) != b.alive(x, y));
    }
  }
  return result;
}

const life::Grid glider = grid_of({
    ".#....",
    "..#...",
    "###...",
    "......",
    "......",
    "......",
});

}  // namespace

TEST_CASE("a shift of the torus commutes with step, for each rule") {
  rc::prop("step(shift(g), r) == shift(step(g, r))", [] {
    const life::Grid grid = *life::test::grid();
    const life::Rule rule = *life::test::rule();
    const auto dx = *rc::gen::inRange<std::size_t>(0, grid.width());
    const auto dy = *rc::gen::inRange<std::size_t>(0, grid.height());
    RC_ASSERT(life::step(life::test::shifted(grid, dx, dy), rule) ==
              life::test::shifted(life::step(grid, rule), dx, dy));
  });
}

TEST_CASE("the transpose of a grid commutes with step, for each rule") {
  rc::prop("step(transpose(g), r) == transpose(step(g, r))", [] {
    const life::Grid grid = *life::test::grid();
    const life::Rule rule = *life::test::rule();
    RC_ASSERT(life::step(transposed(grid), rule) ==
              transposed(life::step(grid, rule)));
  });
}

TEST_CASE("step without a rule is Conway's game") {
  rc::prop("step(g) == step(g, conway)", [] {
    const life::Grid grid = *life::test::grid();
    RC_ASSERT(life::step(grid) == life::step(grid, life::conway));
  });
}

TEST_CASE("in Seeds, no live cell survives") {
  rc::prop("alive(g, c) => !alive(step(g, seeds), c)", [] {
    const life::Grid grid = *life::test::grid();
    const life::Grid next = life::step(grid, life::seeds);
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        RC_ASSERT(!(grid.alive(x, y) && next.alive(x, y)));
      }
    }
  });
}

TEST_CASE("Day & Night treats live and dead cells the same way") {
  rc::prop("step(complement(g)) == complement(step(g))", [] {
    const life::Grid grid = *life::test::grid();
    RC_ASSERT(life::step(complemented(grid), life::day_and_night) ==
              complemented(life::step(grid, life::day_and_night)));
  });
}

TEST_CASE("in Replicator, step distributes over the exclusive or of grids") {
  rc::prop("step(a ^ b) == step(a) ^ step(b)", [] {
    const life::Grid a = *life::test::grid();
    const life::Grid b =
        *life::test::grid_of_size(a.width(), a.height());
    RC_ASSERT(life::step(exclusive_or(a, b), life::replicator) ==
              exclusive_or(life::step(a, life::replicator),
                           life::step(b, life::replicator)));
  });
}

TEST_CASE("in Seeds, a pair of cells gives the two pairs beside it") {
  const life::Grid pair = grid_of({
      "......",
      "......",
      "..##..",
      "......",
      "......",
      "......",
  });
  const life::Grid next = grid_of({
      "......",
      "..##..",
      "......",
      "..##..",
      "......",
      "......",
  });
  REQUIRE(life::step(pair, life::seeds) == next);
}

TEST_CASE("the empty grid stays empty") {
  const life::Grid empty{7, 5};
  REQUIRE(life::step(empty) == empty);
}

TEST_CASE("a block stays") {
  const life::Grid block = grid_of({
      "....",
      ".##.",
      ".##.",
      "....",
  });
  REQUIRE(life::step(block) == block);
}

TEST_CASE("a blinker has period 2") {
  const life::Grid vertical = grid_of({
      ".....",
      "..#..",
      "..#..",
      "..#..",
      ".....",
  });
  const life::Grid horizontal = grid_of({
      ".....",
      ".....",
      ".###.",
      ".....",
      ".....",
  });
  REQUIRE(life::step(vertical) == horizontal);
  REQUIRE(life::step(horizontal) == vertical);
}

TEST_CASE("a glider moves one cell diagonally in 4 generations") {
  REQUIRE(steps(glider, 4) == life::test::shifted(glider, 1, 1));
}

TEST_CASE("a glider crosses the edges and comes back") {
  // 6 x 4 generations move it 6 cells in each direction: once around.
  REQUIRE(steps(glider, 9) == life::test::shifted(steps(glider, 1), 2, 2));
  REQUIRE(steps(glider, 24) == glider);
}

TEST_CASE("on a 1 x 1 torus, the cell is its own 8 neighbours") {
  life::Grid single{1, 1};
  single.set(0, 0, true);
  // 8 live neighbours: the cell dies.
  REQUIRE(life::step(single) == life::Grid{1, 1});
}
