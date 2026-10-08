#include <tfmini/link_monitor.hpp>

namespace tfmini {

LinkMonitor::LinkMonitor(std::chrono::microseconds timeout,
                         std::chrono::microseconds now)
    : timeout_(timeout), last_byte_(now), last_measurement_(now) {}

std::optional<LinkEvent> LinkMonitor::observe(std::chrono::microseconds now,
                                              std::size_t bytes,
                                              std::size_t measurements) {
  if (bytes > 0) {
    last_byte_ = now;
  }
  if (measurements > 0) {
    last_measurement_ = now;
  }
  const Condition next = classify(now, measurements);
  if (next == condition_) {
    return std::nullopt;
  }
  condition_ = next;
  switch (next) {
    case Condition::silent: return LinkEvent::silent;
    case Condition::garbled: return LinkEvent::garbled;
    case Condition::healthy: return LinkEvent::recovered;
  }
  return std::nullopt;
}

// A fault lasts until a measurement arrives, so while no measurement has
// arrived for longer than the timeout the condition is always a fault.
LinkMonitor::Condition LinkMonitor::classify(std::chrono::microseconds now,
                                             std::size_t measurements) const {
  if (measurements > 0) {
    return Condition::healthy;
  }
  if (now - last_byte_ > timeout_) {
    return Condition::silent;
  }
  if (now - last_measurement_ > timeout_) {
    return Condition::garbled;
  }
  return condition_;
}

}  // namespace tfmini
