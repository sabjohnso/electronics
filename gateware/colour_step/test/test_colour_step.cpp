#include "Vcolour_step_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

namespace {

// The value in colour_step_tb.v.
constexpr unsigned step_cycles = 3;

unsigned colour_after(unsigned cycles);

}  // namespace

TEST_CASE("the colour starts at 0 (all channels off)") {
  REQUIRE(colour_after(0) == 0);
  REQUIRE(colour_after(step_cycles - 1) == 0);
}

TEST_CASE("the colour goes to the next value after each step") {
  REQUIRE(colour_after(step_cycles) == 1);
  REQUIRE(colour_after(2 * step_cycles) == 2);
}

TEST_CASE("the colour after n cycles is the number of full steps mod 8") {
  rc::prop("colour(n) == (n / step) mod 8", [](std::uint16_t cycles) {
    RC_ASSERT(colour_after(cycles) == (cycles / step_cycles) % 8);
  });
}

namespace {

// Gives <cycles> rising clock edges to a new colour_step and returns its
// colour.
unsigned colour_after(unsigned cycles) {
  VerilatedContext context;
  Vcolour_step_tb stepper{&context};
  stepper.clk = 0;
  stepper.eval();
  for (unsigned cycle = 0; cycle < cycles; ++cycle) {
    stepper.clk = 1;
    stepper.eval();
    stepper.clk = 0;
    stepper.eval();
  }
  return stepper.colour;
}

}  // namespace
