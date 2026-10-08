#pragma once

// Timing for heartbeats.  Neither class reads a clock: the caller passes
// the current time, which keeps them deterministic and testable.

#include <chrono>

namespace tfmini_net {

// Tells whether a peer has gone silent for longer than its timeout.
class PeerWatch {
 public:
  PeerWatch(std::chrono::microseconds timeout, std::chrono::microseconds now);

  void heard(std::chrono::microseconds now);
  bool lost(std::chrono::microseconds now) const;

 private:
  std::chrono::microseconds timeout_;
  std::chrono::microseconds last_heard_;
};

// Tells when the next heartbeat should be sent.
class HeartbeatTimer {
 public:
  HeartbeatTimer(std::chrono::microseconds interval,
                 std::chrono::microseconds now);

  bool due(std::chrono::microseconds now) const;
  void sent(std::chrono::microseconds now);

 private:
  std::chrono::microseconds interval_;
  std::chrono::microseconds last_sent_;
};

}  // namespace tfmini_net
