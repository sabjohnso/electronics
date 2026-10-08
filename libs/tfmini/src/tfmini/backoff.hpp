#pragma once

// Capped exponential backoff: how long to wait on each retry.

#include <chrono>

namespace tfmini {

// Preconditions: initial <= cap, factor >= 1.
struct BackoffPolicy {
  std::chrono::milliseconds initial;
  unsigned factor;
  std::chrono::milliseconds cap;
};

// The delay for attempt `attempt` (0 = the first attempt):
// min(cap, initial * factor^attempt).
std::chrono::milliseconds retry_delay(const BackoffPolicy& policy,
                                      unsigned attempt);

}  // namespace tfmini
