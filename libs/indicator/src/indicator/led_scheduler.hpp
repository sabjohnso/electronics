#pragma once

// Decides what the LED does as indications arrive and time passes. The
// caller owns the clock and the LED: it reports events, applies the
// returned command, and waits for the command's hold time.
//
// Policy: a repeating pattern gives way at once to the next indication. A
// pattern that ends plays to completion, and indications that arrive
// meanwhile are ignored, so a burst of measurements cannot hide the
// "sensor found" blink.

#include <indicator/led_pattern.hpp>

#include <chrono>
#include <cstddef>
#include <optional>

namespace indicator {

struct LedCommand {
  bool on;
  // How long to hold this level before calling step_elapsed(); nothing
  // means hold it until the next indication.
  std::optional<std::chrono::milliseconds> hold;

  friend bool operator==(const LedCommand&, const LedCommand&) = default;
};

class LedScheduler {
 public:
  // A new command, or nothing if the indication is ignored.
  std::optional<LedCommand> indicate(Indication indication);

  // Call when the current command's hold time has passed. A new command,
  // or nothing if the scheduler is idle.
  std::optional<LedCommand> step_elapsed();

 private:
  LedCommand start(Indication indication);
  LedCommand current_command() const;

  std::optional<LedPattern> playing_;  // nothing when idle
  std::size_t step_ = 0;
};

}  // namespace indicator
