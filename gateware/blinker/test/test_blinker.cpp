#include "Vblinker_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

namespace {

// The value in blinker_tb.v.
constexpr unsigned half_period = 5;

// The output starts low and changes after each half period.
bool expected_output(unsigned cycles) {
  return (cycles / half_period) % 2 == 1;
}

// Gives <cycles> rising clock edges to a new blinker and returns its output.
bool output_after(unsigned cycles) {
  VerilatedContext context;
  Vblinker_tb blinker{&context};
  blinker.clk = 0;
  blinker.eval();
  for (unsigned cycle = 0; cycle < cycles; ++cycle) {
    blinker.clk = 1;
    blinker.eval();
    blinker.clk = 0;
    blinker.eval();
  }
  return blinker.out != 0;
}

}  // namespace

TEST_CASE("the output is low before the first half period ends") {
  REQUIRE_FALSE(output_after(0));
  REQUIRE_FALSE(output_after(half_period - 1));
}

TEST_CASE("the output is high during the second half period") {
  REQUIRE(output_after(half_period));
  REQUIRE(output_after(2 * half_period - 1));
}

TEST_CASE("the output changes after each half period") {
  rc::prop("output after n cycles is (n / half period) mod 2",
           [](std::uint16_t cycles) {
             RC_ASSERT(output_after(cycles) == expected_output(cycles));
           });
}
