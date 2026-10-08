#include <indicator/led_pattern.hpp>

namespace indicator {

using namespace std::chrono_literals;

LedPattern led_pattern(Indication indication) {
  switch (indication) {
    case Indication::waiting_for_sensor:
      return {.steps = {{true, 500ms}, {false, 500ms}}, .repeats = true};
    case Indication::sensor_found:
      return {.steps = {{true, 100ms}, {false, 100ms},
                        {true, 100ms}, {false, 100ms},
                        {true, 100ms}, {false, 100ms}},
              .repeats = false};
    case Indication::measurement:
      return {.steps = {{true, 20ms}, {false, 20ms}}, .repeats = false};
  }
  return {.steps = {}, .repeats = false};
}

}  // namespace indicator
