#include "session_outcome.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

using namespace tfmini_net;
using session_outcome::Outcome;

TEST_CASE("a welcome means the session was joined") {
  const std::vector<ClientEvent> events{Joined{Welcome{}}};
  REQUIRE(session_outcome::after(Outcome{}, events).joined);
}

TEST_CASE("only a rejection for the protocol version stops the client") {
  const std::vector<ClientEvent> version{Rejected{RejectReason::unsupported_version}};
  const std::vector<ClientEvent> full{Rejected{RejectReason::server_full}};
  REQUIRE_FALSE(session_outcome::should_retry(session_outcome::after(Outcome{}, version)));
  REQUIRE(session_outcome::should_retry(session_outcome::after(Outcome{}, full)));
  REQUIRE(session_outcome::should_retry(Outcome{}));
}

TEST_CASE("a joined session restarts the backoff; a failed attempt advances it") {
  rc::prop("next attempt", [](bool joined, std::uint16_t attempt) {
    const Outcome outcome{.joined = joined, .wrong_version = false};
    RC_ASSERT(session_outcome::next_attempt(outcome, attempt) == (joined ? 0u : attempt + 1u));
  });
}

TEST_CASE("outcomes accumulate over the events of a session") {
  rc::prop("after is a fold", [](const std::vector<bool>& joins) {
    std::vector<ClientEvent> events;
    for (bool j : joins) {
      if (j) events.push_back(Joined{Welcome{}});
      else events.push_back(ServerLost{});
    }
    bool any = false;
    for (bool j : joins) any = any || j;
    RC_ASSERT(session_outcome::after(Outcome{}, events).joined == any);
  });
}
