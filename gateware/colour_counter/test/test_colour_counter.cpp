#include "Vcolour_counter.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <vector>

namespace {

unsigned initial_colour();
std::vector<unsigned> colours_for(const std::vector<bool>& advances);

// The number of pulses in <advances> up to each element, modulo 8.
std::vector<unsigned> counts_of(const std::vector<bool>& advances) {
  std::vector<unsigned> counts;
  unsigned count = 0;
  for (bool advance : advances) {
    count = (count + (advance ? 1 : 0)) % 8;
    counts.push_back(count);
  }
  return counts;
}

}  // namespace

TEST_CASE("the counter starts at colour 0 (all channels off)") {
  REQUIRE(initial_colour() == 0);
}

TEST_CASE("the colour is the number of advance pulses, modulo 8") {
  rc::prop("colours(advances) == counts(advances) mod 8",
           [](const std::vector<bool>& advances) {
             RC_ASSERT(colours_for(advances) == counts_of(advances));
           });
}

namespace {

unsigned initial_colour() {
  VerilatedContext context;
  Vcolour_counter counter{&context};
  counter.clk = 0;
  counter.advance = 0;
  counter.eval();
  return counter.colour;
}

// Gives one value of <advances> to a new colour_counter at each rising
// clock edge, and records the colour after each edge.
std::vector<unsigned> colours_for(const std::vector<bool>& advances) {
  VerilatedContext context;
  Vcolour_counter counter{&context};
  counter.clk = 0;
  counter.eval();

  std::vector<unsigned> colours;
  for (bool advance : advances) {
    counter.advance = advance;
    counter.clk = 1;
    counter.eval();
    counter.clk = 0;
    counter.eval();
    colours.push_back(counter.colour);
  }
  return colours;
}

}  // namespace
