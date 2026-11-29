#include "generators.hpp"

#include <wireworld/grid.hpp>
#include <wireworld/text.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

TEST_CASE("parse is the inverse of print") {
  rc::prop("parse(print(g)) == g", [] {
    const wireworld::Grid grid = *wireworld::test::grid();
    RC_ASSERT(wireworld::parse(wireworld::print(grid)) == std::optional{grid});
  });
}

TEST_CASE("print gives one character for each cell and one line for each row") {
  wireworld::Grid grid{4, 2};
  grid.set(0, 0, wireworld::Cell::tail);
  grid.set(1, 0, wireworld::Cell::head);
  grid.set(2, 0, wireworld::Cell::conductor);
  grid.set(3, 1, wireworld::Cell::conductor);
  REQUIRE(wireworld::print(grid) == "tH#.\n...#\n");
}

TEST_CASE("parse accepts a last row without a line end") {
  REQUIRE(wireworld::parse("#.\n.H") == wireworld::parse("#.\n.H\n"));
}

TEST_CASE("parse rejects text that is not a grid") {
  REQUIRE_FALSE(wireworld::parse("").has_value());
  REQUIRE_FALSE(wireworld::parse("\n").has_value());
  REQUIRE_FALSE(wireworld::parse("##\n#\n").has_value());
  REQUIRE_FALSE(wireworld::parse("#x\n").has_value());
}
