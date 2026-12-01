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

// One step of the mix: the seed rotates 5 bits to the left, and the count
// of the period goes into it by exclusive or.
std::uint16_t mixed(std::uint16_t seed, std::uint16_t count) {
  const auto rotated =
      static_cast<std::uint16_t>((seed << 5) | (seed >> 11));
  return static_cast<std::uint16_t>(rotated ^ count);
}

// The mix of the counts of the first <periods> periods, or 1 for 0.
std::uint16_t expected_seed(const std::vector<Period>& waveform) {
  std::uint16_t seed = 0;
  for (std::size_t i = 0; i < periods; ++i) {
    seed = mixed(seed, static_cast<std::uint16_t>(waveform[i].high +
                                                  waveform[i].low));
  }
  return seed == 0 ? 1 : seed;
}

rc::Gen<std::vector<Period>> waveform() {
  const auto level = rc::gen::inRange<std::uint16_t>(3, 300);
  return rc::gen::container<std::vector<Period>>(
      periods + 2, rc::gen::build<Period>(rc::gen::set(&Period::high, level),
                                          rc::gen::set(&Period::low, level)));
}

}  // namespace

TEST_CASE("the seed mixes the clock count of each of the first periods") {
  rc::prop("seed == mix of the periods, once", [] {
    // The synchronizer starts high, so the module sees a rising edge only
    // after a low level of at least 2 cycles.
    const auto start = *rc::gen::inRange<std::uint16_t>(2, 50);
    const auto periods_of_slow = *waveform();
    RC_ASSERT(measure(start, periods_of_slow).seeds ==
              std::vector<std::uint16_t>{expected_seed(periods_of_slow)});
  });
}

TEST_CASE("one cycle more in one period and less in another changes the seed") {
  rc::prop("seed(w) != seed(w with +1 and -1)", [] {
    const auto original = *waveform();
    const auto longer = *rc::gen::inRange<std::size_t>(0, periods);
    const auto offset = *rc::gen::inRange<std::size_t>(1, periods);
    const std::size_t shorter = (longer + offset) % periods;
    auto changed = original;
    ++changed[longer].low;
    --changed[shorter].low;
    RC_ASSERT(measure(5, original).seeds != measure(5, changed).seeds);
  });
}

TEST_CASE("a mix of 0 gives the seed 1") {
  // The last count cancels the mix of the counts before it.
  std::vector<Period> periods_of_slow(periods + 1, Period{50, 60});
  std::uint16_t seed = 0;
  for (std::size_t i = 0; i + 1 < periods; ++i) {
    seed = mixed(seed, 110);
  }
  const std::uint16_t last = mixed(seed, 0);
  periods_of_slow[periods - 1] = Period{static_cast<std::uint16_t>(last / 2),
                                        static_cast<std::uint16_t>(last - last / 2)};
  REQUIRE(last >= 6);
  REQUIRE(expected_seed(periods_of_slow) == 1);
  REQUIRE(measure(3, periods_of_slow).seeds == std::vector<std::uint16_t>{1});
}

TEST_CASE("no slow edge gives no seed") {
  REQUIRE(measure(1000, {}).seeds.empty());
}
