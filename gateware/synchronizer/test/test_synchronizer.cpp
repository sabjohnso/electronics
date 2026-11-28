#include "Vsynchronizer.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <vector>

namespace {

// The number of flip-flops between the input and the output.
constexpr std::size_t stages = 2;

// The level of the input before the first clock edge: the idle level of a
// line with a pull-up resistor.
constexpr bool idle_level = true;

std::vector<bool> outputs_for(const std::vector<bool>& levels);

// The outputs after each edge for the inputs <levels>, with the idle level
// first.  The first flip-flop takes the input at edge e and the last
// flip-flop gives it after edge e + stages - 1, so the output after edge e
// is the input at edge e - (stages - 1).
std::vector<bool> delayed(const std::vector<bool>& levels) {
  constexpr std::size_t lag = stages - 1;
  std::vector<bool> result;
  for (std::size_t edge = 0; edge < levels.size(); ++edge) {
    result.push_back(edge < lag ? idle_level : levels[edge - lag]);
  }
  return result;
}

}  // namespace

TEST_CASE("the synchronizer gives its input two clock edges later") {
  rc::prop("outputs(levels) == delayed(levels)",
           [](const std::vector<bool>& levels) {
             RC_ASSERT(outputs_for(levels) == delayed(levels));
           });
}

namespace {

// Gives one level of <levels> to a new synchronizer before each rising clock
// edge, and records the output after each edge.
std::vector<bool> outputs_for(const std::vector<bool>& levels) {
  VerilatedContext context;
  Vsynchronizer synchronizer{&context};
  synchronizer.clk = 0;
  synchronizer.eval();

  std::vector<bool> outputs;
  for (bool level : levels) {
    synchronizer.in = level;
    synchronizer.clk = 1;
    synchronizer.eval();
    synchronizer.clk = 0;
    synchronizer.eval();
    outputs.push_back(synchronizer.out != 0);
  }
  return outputs;
}

}  // namespace
