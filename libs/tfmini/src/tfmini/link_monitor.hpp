#pragma once

// Watches the link to the sensor and reports when it fails or recovers.
//
// The monitor never reads a clock: the caller passes the current time on
// every call, which keeps it deterministic and testable on the host.

#include <chrono>
#include <cstddef>
#include <optional>

namespace tfmini {

enum class LinkEvent {
  silent,     // no bytes for longer than the timeout: wiring or power
  garbled,    // bytes, but no valid measurement: baud rate or noise
  recovered,  // valid measurements again after silent or garbled
};

class LinkMonitor {
 public:
  // `now` is the time the link is expected to start working.
  LinkMonitor(std::chrono::microseconds timeout,
              std::chrono::microseconds now);

  // Record one read of `bytes` bytes that completed `measurements`
  // measurements. Returns an event only when the link's condition changes,
  // so each fault is reported once, when it starts.
  std::optional<LinkEvent> observe(std::chrono::microseconds now,
                                   std::size_t bytes,
                                   std::size_t measurements);

 private:
  enum class Condition { healthy, silent, garbled };

  Condition classify(std::chrono::microseconds now,
                     std::size_t measurements) const;

  std::chrono::microseconds timeout_;
  std::chrono::microseconds last_byte_;
  std::chrono::microseconds last_measurement_;
  Condition condition_ = Condition::healthy;
};

}  // namespace tfmini
