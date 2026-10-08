#include <tfmini/backoff.hpp>

#include <algorithm>

namespace tfmini {

namespace {

// min(cap, delay * factor), without forming a product larger than cap.
std::chrono::milliseconds grow(std::chrono::milliseconds delay,
                               const BackoffPolicy& policy) {
  if (delay > policy.cap / policy.factor) {
    return policy.cap;
  }
  return std::min(policy.cap, delay * policy.factor);
}

}  // namespace

std::chrono::milliseconds retry_delay(const BackoffPolicy& policy,
                                      unsigned attempt) {
  // Grow one step at a time and stop at the cap, so the loop runs at most
  // log_factor(cap / initial) times however large `attempt` is.
  if (policy.factor == 1) {
    return policy.initial;
  }
  std::chrono::milliseconds delay = policy.initial;
  for (unsigned i = 0; i < attempt && delay < policy.cap; ++i) {
    delay = grow(delay, policy);
  }
  return delay;
}

}  // namespace tfmini
