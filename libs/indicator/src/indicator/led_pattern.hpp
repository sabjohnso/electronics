#pragma once

// What the status LED shows for each thing worth signalling.

#include <chrono>
#include <vector>

namespace indicator {

enum class Indication {
  waiting_for_sensor,  // booted; the sensor has not answered yet
  sensor_found,        // the sensor answered the version request
  measurement,         // one valid measurement arrived
};

struct LedStep {
  bool on;
  std::chrono::milliseconds duration;

  friend bool operator==(const LedStep&, const LedStep&) = default;
};

struct LedPattern {
  std::vector<LedStep> steps;
  bool repeats;  // play again until another indication replaces it
};

LedPattern led_pattern(Indication indication);

}  // namespace indicator
