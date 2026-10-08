#include <indicator/led_pattern.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <chrono>
#include <numeric>
#include <vector>

using namespace std::chrono_literals;
using indicator::Indication;
using indicator::LedStep;

namespace {

rc::Gen<Indication> indications() {
  return rc::gen::element(Indication::waiting_for_sensor,
                          Indication::sensor_found, Indication::measurement);
}

std::chrono::milliseconds total(const indicator::LedPattern& p) {
  return std::accumulate(
      p.steps.begin(), p.steps.end(), std::chrono::milliseconds{0},
      [](auto sum, const LedStep& s) { return sum + s.duration; });
}

}  // namespace

TEST_CASE("waiting for the sensor blinks at 1 Hz until told otherwise") {
  const auto p = indicator::led_pattern(Indication::waiting_for_sensor);
  REQUIRE(p.steps == std::vector<LedStep>{{true, 500ms}, {false, 500ms}});
  REQUIRE(p.repeats);
}

TEST_CASE("finding the sensor blinks three times quickly") {
  const auto p = indicator::led_pattern(Indication::sensor_found);
  REQUIRE(p.steps == std::vector<LedStep>{{true, 100ms}, {false, 100ms},
                                          {true, 100ms}, {false, 100ms},
                                          {true, 100ms}, {false, 100ms}});
  REQUIRE_FALSE(p.repeats);
}

TEST_CASE("a measurement flashes for 20 ms") {
  const auto p = indicator::led_pattern(Indication::measurement);
  REQUIRE(p.steps == std::vector<LedStep>{{true, 20ms}, {false, 20ms}});
  REQUIRE_FALSE(p.repeats);
}

TEST_CASE("a measurement flash fits between frames at 10 Hz") {
  REQUIRE(total(indicator::led_pattern(Indication::measurement)) < 100ms);
}

TEST_CASE("LED pattern properties") {
  rc::prop("every pattern starts with the LED on, so it shows at once",
           [] {
             const auto p = indicator::led_pattern(*indications());
             RC_ASSERT(!p.steps.empty());
             RC_ASSERT(p.steps.front().on);
           });

  rc::prop("every step lasts a positive time", [] {
    for (const auto& s : indicator::led_pattern(*indications()).steps) {
      RC_ASSERT(s.duration > 0ms);
    }
  });

  rc::prop("a pattern that ends leaves the LED off", [] {
    const auto p = indicator::led_pattern(*indications());
    RC_PRE(!p.repeats);
    RC_ASSERT(!p.steps.back().on);
  });

  rc::prop("steps alternate between on and off", [] {
    const auto p = indicator::led_pattern(*indications());
    for (std::size_t i = 1; i < p.steps.size(); ++i) {
      RC_ASSERT(p.steps[i].on != p.steps[i - 1].on);
    }
  });

  rc::prop("a repeating pattern has an on step and an off step", [] {
    const auto p = indicator::led_pattern(*indications());
    RC_PRE(p.repeats);
    RC_ASSERT(p.steps.size() >= 2u);
  });
}
