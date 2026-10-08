#pragma once

// Wall-clock time, set from the network by SNTP.

#include <chrono>

namespace wall_clock {

// Starts synchronizing with `server` in the background.
void start(const char* server);

// Microseconds since 1970-01-01T00:00:00Z, or 0 until the first
// synchronization.
std::chrono::microseconds now();

}  // namespace wall_clock
