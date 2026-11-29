#include "generators.hpp"

#include <wireworld/grid.hpp>
#include <wireworld/text.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <string_view>

namespace {

// A grid from its text form; the text of each test is valid.
wireworld::Grid grid_of(std::string_view text) {
  return *wireworld::parse(text);
}

wireworld::Grid steps(wireworld::Grid grid, std::size_t count) {
  for (std::size_t generation = 0; generation < count; ++generation) {
    grid = wireworld::step(grid);
  }
  return grid;
}

wireworld::Grid transposed(const wireworld::Grid& grid) {
  wireworld::Grid result{grid.height(), grid.width()};
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      result.set(y, x, grid.at(x, y));
    }
  }
  return result;
}

bool has_electron(const wireworld::Grid& grid) {
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      const wireworld::Cell cell = grid.at(x, y);
      if (cell == wireworld::Cell::head || cell == wireworld::Cell::tail) {
        return true;
      }
    }
  }
  return false;
}

// A wire with a diode that lets electrons go from the left to the right.
// The electron starts at the left end.
constexpr std::string_view diode_forward =
    ".............\n"
    ".............\n"
    "......##.....\n"
    "tH#####.####.\n"
    "......##.....\n"
    ".............\n"
    ".............\n";

// The same diode, with the electron at the right end.
constexpr std::string_view diode_backward =
    ".............\n"
    ".............\n"
    "......##.....\n"
    "#######.##Ht.\n"
    "......##.....\n"
    ".............\n"
    ".............\n";

// A loop of 12 cells with one electron.
constexpr std::string_view clock_12 =
    "........\n"
    "..tH##..\n"
    ".#....#.\n"
    ".#....#.\n"
    "..####..\n"
    "........\n";

}  // namespace

TEST_CASE("a shift of the torus commutes with step") {
  rc::prop("step(shift(g)) == shift(step(g))", [] {
    const wireworld::Grid grid = *wireworld::test::grid();
    const auto dx = *rc::gen::inRange<std::size_t>(0, grid.width());
    const auto dy = *rc::gen::inRange<std::size_t>(0, grid.height());
    RC_ASSERT(wireworld::step(wireworld::test::shifted(grid, dx, dy)) ==
              wireworld::test::shifted(wireworld::step(grid), dx, dy));
  });
}

TEST_CASE("the transpose of a grid commutes with step") {
  rc::prop("step(transpose(g)) == transpose(step(g))", [] {
    const wireworld::Grid grid = *wireworld::test::grid();
    RC_ASSERT(wireworld::step(transposed(grid)) ==
              transposed(wireworld::step(grid)));
  });
}

TEST_CASE("step keeps the empty cells and only those") {
  rc::prop("empty(g, c) == empty(step(g), c)", [] {
    const wireworld::Grid grid = *wireworld::test::grid();
    const wireworld::Grid next = wireworld::step(grid);
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        RC_ASSERT((grid.at(x, y) == wireworld::Cell::empty) ==
                  (next.at(x, y) == wireworld::Cell::empty));
      }
    }
  });
}

TEST_CASE("a head becomes a tail and a tail becomes a conductor") {
  rc::prop("head -> tail, tail -> conductor", [] {
    const wireworld::Grid grid = *wireworld::test::grid();
    const wireworld::Grid next = wireworld::step(grid);
    for (std::size_t y = 0; y < grid.height(); ++y) {
      for (std::size_t x = 0; x < grid.width(); ++x) {
        if (grid.at(x, y) == wireworld::Cell::head) {
          RC_ASSERT(next.at(x, y) == wireworld::Cell::tail);
        }
        if (grid.at(x, y) == wireworld::Cell::tail) {
          RC_ASSERT(next.at(x, y) == wireworld::Cell::conductor);
        }
      }
    }
  });
}

TEST_CASE("a grid with no electrons does not change") {
  rc::prop("step(g) == g", [] {
    const wireworld::Grid grid = *wireworld::test::grid_without_electrons();
    RC_ASSERT(wireworld::step(grid) == grid);
  });
}

TEST_CASE("an electron moves one cell along a wire") {
  REQUIRE(wireworld::step(grid_of("......\n"
                                  "tH###.\n"
                                  "......\n")) ==
          grid_of("......\n"
                  "#tH##.\n"
                  "......\n"));
}

TEST_CASE("a conductor with 3 head neighbours stays a conductor") {
  REQUIRE(wireworld::step(grid_of("...\n"
                                  "HHH\n"
                                  ".#.\n"
                                  "...\n")) ==
          grid_of("...\n"
                  "ttt\n"
                  ".#.\n"
                  "...\n"));
}

TEST_CASE("a diode lets an electron through from the left") {
  REQUIRE(steps(grid_of(diode_forward), 9).at(10, 3) ==
          wireworld::Cell::head);
  REQUIRE_FALSE(has_electron(steps(grid_of(diode_forward), 20)));
}

TEST_CASE("a diode stops an electron from the right") {
  // The electron gets into the diode, but not to the wire on its left.
  REQUIRE(steps(grid_of(diode_backward), 2).at(8, 3) ==
          wireworld::Cell::head);
  for (std::size_t generation = 1; generation <= 20; ++generation) {
    INFO(generation);
    REQUIRE(steps(grid_of(diode_backward), generation).at(4, 3) !=
            wireworld::Cell::head);
  }
  REQUIRE_FALSE(has_electron(steps(grid_of(diode_backward), 20)));
}

TEST_CASE("a loop of 12 cells has a period of 12 generations") {
  const wireworld::Grid start = grid_of(clock_12);
  for (std::size_t generation = 1; generation < 12; ++generation) {
    INFO(generation);
    REQUIRE_FALSE(steps(start, generation) == start);
  }
  REQUIRE(steps(start, 12) == start);
}
