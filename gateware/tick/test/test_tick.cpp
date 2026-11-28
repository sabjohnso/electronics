#include "Vtick_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The value in tick_tb.v.
constexpr std::size_t period_cycles = 5;

std::vector<bool> pulses_for(std::size_t cycles);

// The cycles of a pulse: the last cycle of each full period.
std::vector<bool> expected_pulses(std::size_t cycles) {
  std::vector<bool> pulses;
  for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
    pulses.push_back((cycle + 1) % period_cycles == 0);
  }
  return pulses;
}

}  // namespace

TEST_CASE("the tick pulses in the last cycle of each period") {
  rc::prop("pulses(n) == last cycle of each period",
           [](std::uint8_t cycles) {
             RC_ASSERT(pulses_for(cycles) == expected_pulses(cycles));
           });
}

namespace {

// Records the pulse output of a new tick in each of <cycles> clock cycles,
// before the rising edge that ends the cycle.
std::vector<bool> pulses_for(std::size_t cycles) {
  VerilatedContext context;
  Vtick_tb ticker{&context};
  ticker.clk = 0;
  ticker.eval();

  std::vector<bool> pulses;
  for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
    pulses.push_back(ticker.pulse != 0);
    ticker.clk = 1;
    ticker.eval();
    ticker.clk = 0;
    ticker.eval();
  }
  return pulses;
}

}  // namespace
