#include <indicator/led_scheduler.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <chrono>
#include <optional>
#include <vector>

using namespace std::chrono_literals;
using indicator::Indication;
using indicator::LedCommand;

namespace {

rc::Gen<Indication> indications() {
  return rc::gen::element(Indication::waiting_for_sensor,
                          Indication::sensor_found, Indication::measurement);
}

LedCommand command_for(const indicator::LedStep& step) {
  return {.on = step.on, .hold = step.duration};
}

constexpr LedCommand kDarkUntilTold{.on = false, .hold = std::nullopt};

// The commands a scheduler gives while it plays `indication` without
// interruption for `steps` step changes.
std::vector<LedCommand> play(Indication indication, std::size_t steps) {
  indicator::LedScheduler scheduler;
  std::vector<LedCommand> commands{*scheduler.indicate(indication)};
  for (std::size_t i = 0; i < steps; ++i) {
    if (const auto c = scheduler.step_elapsed()) {
      commands.push_back(*c);
    }
  }
  return commands;
}

}  // namespace

TEST_CASE("an idle scheduler keeps the LED as it is when time passes") {
  indicator::LedScheduler scheduler;
  REQUIRE_FALSE(scheduler.step_elapsed().has_value());
}

TEST_CASE("a measurement flash ends with the LED dark until told") {
  REQUIRE(play(Indication::measurement, 2) ==
          std::vector<LedCommand>{{true, 20ms}, {false, 20ms}, kDarkUntilTold});
}

TEST_CASE("the waiting blink repeats") {
  REQUIRE(play(Indication::waiting_for_sensor, 3) ==
          std::vector<LedCommand>{
              {true, 500ms}, {false, 500ms}, {true, 500ms}, {false, 500ms}});
}

TEST_CASE("measurements during the sensor-found blink are ignored") {
  indicator::LedScheduler scheduler;
  scheduler.indicate(Indication::sensor_found);
  REQUIRE_FALSE(scheduler.indicate(Indication::measurement).has_value());
  REQUIRE(scheduler.step_elapsed() == LedCommand{false, 100ms});
}

TEST_CASE("LED scheduler properties") {
  rc::prop("an uninterrupted pattern plays its steps in order", [] {
    const auto indication = *indications();
    const auto pattern = indicator::led_pattern(indication);
    const auto cycles = *rc::gen::inRange<std::size_t>(1, 4);
    const std::size_t steps =
        pattern.repeats ? cycles * pattern.steps.size()
                        : pattern.steps.size();

    // play() returns the command from indicate() plus one per step change.
    std::vector<LedCommand> expected;
    for (std::size_t i = 0; i <= steps; ++i) {
      const bool ended = !pattern.repeats && i == pattern.steps.size();
      expected.push_back(
          ended ? kDarkUntilTold
                : command_for(pattern.steps[i % pattern.steps.size()]));
    }
    RC_ASSERT(play(indication, steps) == expected);
  });

  rc::prop("indications during a pattern that ends change nothing", [] {
    const auto first = *indications();
    RC_PRE(!indicator::led_pattern(first).repeats);
    const auto interruptions =
        *rc::gen::container<std::vector<Indication>>(indications());
    const std::size_t steps = indicator::led_pattern(first).steps.size();

    indicator::LedScheduler scheduler;
    std::vector<LedCommand> commands{*scheduler.indicate(first)};
    for (const auto i : interruptions) {
      RC_ASSERT(!scheduler.indicate(i).has_value());
    }
    for (std::size_t i = 0; i < steps; ++i) {
      commands.push_back(*scheduler.step_elapsed());
    }
    RC_ASSERT(commands == play(first, steps));
  });

  rc::prop("a repeating pattern gives way at once to the next indication",
           [] {
             const auto next = *indications();
             const auto elapsed = *rc::gen::inRange<std::size_t>(0, 6);
             indicator::LedScheduler scheduler;
             scheduler.indicate(Indication::waiting_for_sensor);
             for (std::size_t i = 0; i < elapsed; ++i) {
               scheduler.step_elapsed();
             }
             RC_ASSERT(scheduler.indicate(next) ==
                       std::optional{command_for(
                           indicator::led_pattern(next).steps.front())});
           });

  rc::prop("after a pattern ends, the next indication starts at once", [] {
    const auto first = *indications();
    const auto next = *indications();
    RC_PRE(!indicator::led_pattern(first).repeats);
    indicator::LedScheduler scheduler;
    scheduler.indicate(first);
    for (std::size_t i = 0; i < indicator::led_pattern(first).steps.size();
         ++i) {
      scheduler.step_elapsed();
    }
    RC_ASSERT(scheduler.indicate(next) ==
              std::optional{
                  command_for(indicator::led_pattern(next).steps.front())});
  });
}
