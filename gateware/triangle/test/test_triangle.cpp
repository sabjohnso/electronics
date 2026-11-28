#include "Vtriangle_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

namespace {

// The values in triangle_tb.v.
constexpr unsigned top_level = 7;
constexpr unsigned step_cycles = 2;

unsigned level_after(unsigned cycles);

// The triangle wave: up from 0 to top_level, then down to 1, then again.
unsigned expected_level(unsigned cycles) {
  const unsigned step = (cycles / step_cycles) % (2 * top_level);
  return step <= top_level ? step : 2 * top_level - step;
}

}  // namespace

TEST_CASE("the level starts at 0") { REQUIRE(level_after(0) == 0); }

TEST_CASE("the level reaches the top, then goes down") {
  REQUIRE(level_after(top_level * step_cycles) == top_level);
  REQUIRE(level_after((top_level + 1) * step_cycles) == top_level - 1);
  REQUIRE(level_after(2 * top_level * step_cycles) == 0);
}

TEST_CASE("the level after n cycles follows the triangle wave") {
  rc::prop("level(n) == triangle(n / step)", [](std::uint16_t cycles) {
    RC_ASSERT(level_after(cycles) == expected_level(cycles));
  });
}

namespace {

// Gives <cycles> rising clock edges to a new triangle and returns its level.
unsigned level_after(unsigned cycles) {
  VerilatedContext context;
  Vtriangle_tb wave{&context};
  wave.clk = 0;
  wave.eval();
  for (unsigned cycle = 0; cycle < cycles; ++cycle) {
    wave.clk = 1;
    wave.eval();
    wave.clk = 0;
    wave.eval();
  }
  return wave.level;
}

}  // namespace
