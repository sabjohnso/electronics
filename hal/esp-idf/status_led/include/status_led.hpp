#pragma once

// The blue LED on GPIO2 of the ESP32 DevKit V1.

#include <indicator/led_pattern.hpp>

namespace status_led {

// Starts the task that plays LED patterns. Call once, before show().
void start();

// Asks the LED to show `indication`. Never blocks: if the LED task is
// behind, or start() has not run, the request is dropped.
void show(indicator::Indication indication);

}  // namespace status_led
