#include "Vpwm_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The value in pwm_tb.v: a duty of 3 bits, and a period of 8 cycles.
constexpr unsigned period = 8;

std::vector<bool> outputs(const std::vector<std::uint8_t>& duties);
unsigned duty_of_period(const std::vector<std::uint8_t>& duties,
                        std::size_t period_index);

}  // namespace

TEST_CASE("the output is low in the first period") {
  const std::vector<bool> out = outputs(std::vector<std::uint8_t>(period, 7));
  for (std::size_t cycle = 0; cycle < period; ++cycle) {
    REQUIRE_FALSE(out.at(cycle));
  }
}

TEST_CASE("in each period, the output is high for the first duty cycles") {
  rc::prop("out[period p, cycle i] == (i < duty at the end of period p - 1)",
           [] {
             const auto periods = *rc::gen::inRange<std::size_t>(1, 20);
             const auto duties = *rc::gen::container<std::vector<std::uint8_t>>(
                 periods * period, rc::gen::inRange<std::uint8_t>(0, period));
             const std::vector<bool> out = outputs(duties);
             for (std::size_t p = 1; p < periods; ++p) {
               const unsigned duty = duty_of_period(duties, p);
               for (std::size_t i = 0; i < period; ++i) {
                 RC_ASSERT(out.at(p * period + i) == (i < duty));
               }
             }
           });
}

namespace {

// The duty that period <period_index> uses: the duty input in the last
// cycle of the period before it.
unsigned duty_of_period(const std::vector<std::uint8_t>& duties,
                        std::size_t period_index) {
  return duties.at(period_index * period - 1);
}

// Sets the duty input to duties[k] in cycle k, and returns the output in
// each cycle.
std::vector<bool> outputs(const std::vector<std::uint8_t>& duties) {
  VerilatedContext context;
  Vpwm_tb modulator{&context};
  std::vector<bool> out;
  modulator.clk = 0;
  modulator.eval();
  for (const std::uint8_t duty : duties) {
    modulator.duty = duty;
    modulator.eval();
    out.push_back(modulator.out != 0);
    modulator.clk = 1;
    modulator.eval();
    modulator.clk = 0;
    modulator.eval();
  }
  return out;
}

}  // namespace
