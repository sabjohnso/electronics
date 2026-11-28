#include "Vdebouncer_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The value in debouncer_tb.v.
constexpr std::size_t stable_cycles = 4;

// The two flip-flops of the synchronizer delay the input by 2 cycles.
constexpr std::size_t settle_cycles = stable_cycles + 2;

// The level of the input before the first clock edge: the idle level of a
// switch with a pull-up resistor.
constexpr bool idle_level = true;

// A level that the input holds for a number of clock cycles.
struct Hold {
  bool level;
  std::uint8_t cycles;
};

// The input at each rising clock edge, and the output after that edge.
struct Trace {
  std::vector<bool> input;
  std::vector<bool> output;
};

bool initial_output();
Trace debounce(const std::vector<Hold>& holds);

// The inputs at the edges <first> to <last>, both included.  The edges
// before the first edge have the idle level.
std::vector<bool> inputs_between(const Trace& trace, std::ptrdiff_t first,
                                 std::ptrdiff_t last) {
  std::vector<bool> inputs;
  for (std::ptrdiff_t edge = first; edge <= last; ++edge) {
    inputs.push_back(edge < 0 ? idle_level : trace.input[edge]);
  }
  return inputs;
}

bool all_equal(const std::vector<bool>& levels, bool level) {
  return std::ranges::all_of(levels, [level](bool l) { return l == level; });
}

bool has_run(const std::vector<bool>& levels, bool level, std::size_t length) {
  std::size_t run = 0;
  for (bool l : levels) {
    run = l == level ? run + 1 : 0;
    if (run == length) {
      return true;
    }
  }
  return false;
}

}  // namespace

namespace rc {

template <>
struct Arbitrary<Hold> {
  static Gen<Hold> arbitrary() {
    return gen::build<Hold>(
        gen::set(&Hold::level),
        gen::set(&Hold::cycles, gen::inRange<std::uint8_t>(1, 13)));
  }
};

}  // namespace rc

TEST_CASE("the output starts at the idle level") {
  REQUIRE(initial_output() == idle_level);
}

TEST_CASE("a level that the input holds long enough reaches the output") {
  rc::prop("input stable for STABLE_CYCLES + 2 edges => output == input",
           [](const std::vector<Hold>& holds) {
             const Trace trace = debounce(holds);
             const auto edges = static_cast<std::ptrdiff_t>(trace.input.size());
             for (std::ptrdiff_t edge = 0; edge < edges; ++edge) {
               const bool level = trace.input[edge];
               const auto window = inputs_between(
                   trace, edge - static_cast<std::ptrdiff_t>(settle_cycles) + 1,
                   edge);
               if (all_equal(window, level)) {
                 RC_ASSERT(trace.output[edge] == level);
               }
             }
           });
}

TEST_CASE("the output changes only after the new level is stable") {
  rc::prop("each change follows STABLE_CYCLES edges of the new level",
           [](const std::vector<Hold>& holds) {
             const Trace trace = debounce(holds);
             const auto edges = static_cast<std::ptrdiff_t>(trace.input.size());
             bool previous = initial_output();
             for (std::ptrdiff_t edge = 0; edge < edges; ++edge) {
               const bool level = trace.output[edge];
               if (level != previous) {
                 const auto window = inputs_between(
                     trace,
                     edge - static_cast<std::ptrdiff_t>(settle_cycles) + 1,
                     edge);
                 RC_ASSERT(has_run(window, level, stable_cycles));
               }
               previous = level;
             }
           });
}

namespace {

bool initial_output() {
  VerilatedContext context;
  Vdebouncer_tb debouncer{&context};
  debouncer.clk = 0;
  debouncer.in = idle_level;
  debouncer.eval();
  return debouncer.out != 0;
}

// Gives the levels of <holds> to a new debouncer, one level at each rising
// clock edge, and records the output after each edge.
Trace debounce(const std::vector<Hold>& holds) {
  VerilatedContext context;
  Vdebouncer_tb debouncer{&context};
  debouncer.clk = 0;
  debouncer.in = idle_level;
  debouncer.eval();

  Trace trace;
  for (const Hold& hold : holds) {
    for (unsigned cycle = 0; cycle < hold.cycles; ++cycle) {
      debouncer.in = hold.level;
      debouncer.clk = 1;
      debouncer.eval();
      debouncer.clk = 0;
      debouncer.eval();
      trace.input.push_back(hold.level);
      trace.output.push_back(debouncer.out != 0);
    }
  }
  return trace;
}

}  // namespace
