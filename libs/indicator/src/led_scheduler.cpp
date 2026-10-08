#include <indicator/led_scheduler.hpp>

namespace indicator {

std::optional<LedCommand> LedScheduler::indicate(Indication indication) {
  if (playing_ && !playing_->repeats) {
    return std::nullopt;
  }
  return start(indication);
}

std::optional<LedCommand> LedScheduler::step_elapsed() {
  if (!playing_) {
    return std::nullopt;
  }
  if (++step_ < playing_->steps.size()) {
    return current_command();
  }
  if (playing_->repeats) {
    step_ = 0;
    return current_command();
  }
  playing_.reset();
  return LedCommand{.on = false, .hold = std::nullopt};
}

LedCommand LedScheduler::start(Indication indication) {
  playing_ = led_pattern(indication);
  step_ = 0;
  return current_command();
}

LedCommand LedScheduler::current_command() const {
  const LedStep& step = playing_->steps[step_];
  return {.on = step.on, .hold = step.duration};
}

}  // namespace indicator
