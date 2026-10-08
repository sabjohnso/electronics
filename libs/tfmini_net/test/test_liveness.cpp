#include <tfmini_net/liveness.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <chrono>
#include <cstdint>

using namespace std::chrono_literals;
using us = std::chrono::microseconds;

namespace {
us at(std::uint32_t n) { return us{n}; }
}  // namespace

TEST_CASE("a peer is lost exactly when it has been silent for longer than the timeout") {
  rc::prop("lost iff silent > timeout",
           [](std::uint32_t timeout, std::uint32_t heard, std::uint32_t later) {
             tfmini_net::PeerWatch watch(us{timeout}, at(heard));
             const us now = at(heard) + us{later};
             RC_ASSERT(watch.lost(now) == (us{later} > us{timeout}));
           });
}

TEST_CASE("hearing from a peer restarts its timeout") {
  rc::prop("heard resets", [](std::uint32_t timeout, std::uint32_t gap, std::uint32_t later) {
    tfmini_net::PeerWatch watch(us{timeout}, at(0));
    watch.heard(at(gap));
    RC_ASSERT(watch.lost(at(gap) + us{later}) == (us{later} > us{timeout}));
  });
}

TEST_CASE("a heartbeat is due once per interval") {
  tfmini_net::HeartbeatTimer timer(1000ms, at(0));
  REQUIRE_FALSE(timer.due(us{999'999}));
  REQUIRE(timer.due(us{1'000'000}));
  timer.sent(us{1'000'000});
  REQUIRE_FALSE(timer.due(us{1'999'999}));
  REQUIRE(timer.due(us{2'000'000}));
}

TEST_CASE("a heartbeat is due exactly when an interval has passed since the last one") {
  rc::prop("due iff elapsed >= interval",
           [](std::uint32_t interval, std::uint32_t sent, std::uint32_t later) {
             tfmini_net::HeartbeatTimer timer(us{interval}, at(0));
             timer.sent(at(sent));
             RC_ASSERT(timer.due(at(sent) + us{later}) == (us{later} >= us{interval}));
           });
}
