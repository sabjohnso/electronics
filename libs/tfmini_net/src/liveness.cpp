#include <tfmini_net/liveness.hpp>

namespace tfmini_net {

using std::chrono::microseconds;

PeerWatch::PeerWatch(microseconds timeout, microseconds now)
    : timeout_(timeout), last_heard_(now) {}

void PeerWatch::heard(microseconds now) { last_heard_ = now; }

bool PeerWatch::lost(microseconds now) const {
  return now - last_heard_ > timeout_;
}

HeartbeatTimer::HeartbeatTimer(microseconds interval, microseconds now)
    : interval_(interval), last_sent_(now) {}

bool HeartbeatTimer::due(microseconds now) const {
  return now - last_sent_ >= interval_;
}

void HeartbeatTimer::sent(microseconds now) { last_sent_ = now; }

}  // namespace tfmini_net
