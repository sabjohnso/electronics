#include "Voscillator_seed_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <vector>

namespace {

// The value in oscillator_seed_tb.v.
constexpr std::size_t periods = 4;

// One period of the slow input, in clock cycles: high, then low.  The
// synchronizer needs each level for at least 2 cycles.
struct Period {
  std::uint16_t high;
  std::uint16_t low;
};

// What the module gave: the seed at each valid pulse.
struct Run {
  std::vector<std::uint16_t> seeds;
};

// Drives <slow> low for <start> cycles, then with <waveform>, then low.
Run measure(std::uint16_t start, const std::vector<Period>& waveform) {
  VerilatedContext context;
  Voscillator_seed_tb bench{&context};
  Run run;
  bench.clk = 0;
  bench.slow = 0;
  bench.eval();
  const auto hold = [&bench, &run](bool level, std::size_t cycles) {
    for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
      bench.slow = level;
      bench.clk = 1;
      bench.eval();
      bench.clk = 0;
      bench.eval();
      if (bench.valid) {
        run.seeds.push_back(bench.seed);
      }
    }
  };
  hold(false, start);
  for (const Period& period : waveform) {
    hold(true, period.high);
    hold(false, period.low);
  }
  hold(false, 20);
  return run;
}

// The cycles of the first <periods> periods, modulo 2^16, or 1 for 0.
std::uint16_t expected_seed(const std::vector<Period>& waveform) {
  std::uint32_t cycles = 0;
  for (std::size_t i = 0; i < periods; ++i) {
    cycles += waveform[i].high + waveform[i].low;
  }
  const auto seed = static_cast<std::uint16_t>(cycles);
  return seed == 0 ? 1 : seed;
}

}  // namespace

TEST_CASE("the seed is the clock count of the first periods") {
  rc::prop("seed == sum of the periods, once", [] {
    // The synchronizer starts high, so the module sees a rising edge only
    // after a low level of at least 2 cycles.
    const auto start = *rc::gen::inRange<std::uint16_t>(2, 50);
    const auto level = rc::gen::inRange<std::uint16_t>(2, 300);
    const auto waveform = *rc::gen::container<std::vector<Period>>(
        periods + 2, rc::gen::build<Period>(rc::gen::set(&Period::high, level),
                                            rc::gen::set(&Period::low, level)));
    RC_ASSERT(measure(start, waveform).seeds ==
              std::vector<std::uint16_t>{expected_seed(waveform)});
  });
}

TEST_CASE("a count of 0 modulo 2^16 gives the seed 1") {
  // 4 periods of 16 384 cycles are 65 536 cycles.
  const std::vector<Period> waveform(periods + 1, Period{8192, 8192});
  REQUIRE(measure(3, waveform).seeds == std::vector<std::uint16_t>{1});
}

TEST_CASE("no slow edge gives no seed") {
  REQUIRE(measure(1000, {}).seeds.empty());
}
