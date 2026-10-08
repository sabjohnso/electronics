#include <tfmini_net/client_table.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <set>
#include <vector>

using namespace std::chrono_literals;
using us = std::chrono::microseconds;
using tfmini_net::ClientTable;
using tfmini_net::ConnectionId;

namespace {

constexpr us kTimeout = 3'000'000us;

std::vector<ConnectionId> connections(const ClientTable& table) {
  std::vector<ConnectionId> out;
  for (const auto& c : table.clients()) out.push_back(c.connection);
  std::sort(out.begin(), out.end());
  return out;
}

}  // namespace

TEST_CASE("a client that joins is listed with its UDP port") {
  ClientTable table(4, kTimeout, 100);
  const auto session = table.join(7, 5005, us{0});
  REQUIRE(session.has_value());
  REQUIRE(table.clients().size() == 1);
  REQUIRE(table.clients()[0].connection == 7);
  REQUIRE(table.clients()[0].udp_port == 5005);
  REQUIRE(table.clients()[0].session == *session);
}

TEST_CASE("the table never holds more clients than its capacity") {
  rc::prop("size <= capacity", [](std::uint8_t capacity_byte, std::uint8_t joins) {
    const std::size_t capacity = capacity_byte % 8;
    ClientTable table(capacity, kTimeout, 1);
    std::size_t accepted = 0;
    for (ConnectionId c = 0; c < joins; ++c) {
      if (table.join(c, 1000, us{0})) ++accepted;
    }
    RC_ASSERT(table.clients().size() <= capacity);
    RC_ASSERT(accepted == std::min<std::size_t>(capacity, joins));
  });
}

TEST_CASE("live clients have distinct sessions") {
  rc::prop("unique sessions", [](std::uint32_t first, std::uint8_t joins) {
    ClientTable table(255, kTimeout, first);
    for (ConnectionId c = 0; c < joins; ++c) table.join(c, 1000, us{0});
    std::set<std::uint32_t> sessions;
    for (const auto& client : table.clients()) sessions.insert(client.session);
    RC_ASSERT(sessions.size() == table.clients().size());
  });
}

TEST_CASE("a client that leaves is no longer listed") {
  ClientTable table(4, kTimeout, 1);
  table.join(1, 1000, us{0});
  table.join(2, 1000, us{0});
  table.leave(1);
  REQUIRE(connections(table) == std::vector<ConnectionId>{2});
  table.leave(99);  // unknown: no effect
  REQUIRE(connections(table) == std::vector<ConnectionId>{2});
}

TEST_CASE("expiry removes exactly the clients silent for longer than the timeout") {
  rc::prop("expired iff silent > timeout", [](const std::vector<std::uint32_t>& last_heard,
                                               std::uint32_t now_raw) {
    ClientTable table(last_heard.size(), kTimeout, 1);
    for (ConnectionId c = 0; c < last_heard.size(); ++c) table.join(c, 1000, us{0});
    for (ConnectionId c = 0; c < last_heard.size(); ++c) table.heard(c, us{last_heard[c]});

    const us now = us{now_raw} + us{UINT32_MAX};  // never before any heard()
    std::vector<ConnectionId> expected_expired, expected_kept;
    for (ConnectionId c = 0; c < last_heard.size(); ++c) {
      (now - us{last_heard[c]} > kTimeout ? expected_expired : expected_kept).push_back(c);
    }
    auto expired = table.expire(now);
    std::sort(expired.begin(), expired.end());
    RC_ASSERT(expired == expected_expired);
    RC_ASSERT(connections(table) == expected_kept);
  });
}

TEST_CASE("a seat freed by leaving can be taken again") {
  ClientTable table(1, kTimeout, 1);
  REQUIRE(table.join(1, 1000, us{0}).has_value());
  REQUIRE_FALSE(table.join(2, 1000, us{0}).has_value());
  table.leave(1);
  REQUIRE(table.join(2, 1000, us{0}).has_value());
}
