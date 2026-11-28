#include "Vchange_pulse.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <vector>

namespace {

std::vector<bool> pulses_for(const std::vector<bool>& levels);

// The changes of <levels>: element k is true when level k differs from
// level k - 1.  Element 0 is false, because no level comes before it.
std::vector<bool> changes_of(const std::vector<bool>& levels) {
  std::vector<bool> changes;
  for (std::size_t cycle = 0; cycle < levels.size(); ++cycle) {
    changes.push_back(cycle > 0 && levels[cycle] != levels[cycle - 1]);
  }
  return changes;
}

}  // namespace

TEST_CASE("the first cycle has no pulse, whatever the level") {
  REQUIRE(pulses_for({false}) == std::vector<bool>{false});
  REQUIRE(pulses_for({true}) == std::vector<bool>{false});
}

TEST_CASE("a cycle has a pulse when its level differs from the level before") {
  rc::prop("pulses(levels) == changes(levels)",
           [](const std::vector<bool>& levels) {
             RC_ASSERT(pulses_for(levels) == changes_of(levels));
           });
}

namespace {

// Gives one level of <levels> to a new change_pulse in each clock cycle, and
// records the pulse output of each cycle before its rising clock edge.
std::vector<bool> pulses_for(const std::vector<bool>& levels) {
  VerilatedContext context;
  Vchange_pulse detector{&context};
  detector.clk = 0;
  detector.eval();

  std::vector<bool> pulses;
  for (bool level : levels) {
    detector.level = level;
    detector.eval();
    pulses.push_back(detector.pulse != 0);
    detector.clk = 1;
    detector.eval();
    detector.clk = 0;
    detector.eval();
  }
  return pulses;
}

}  // namespace
