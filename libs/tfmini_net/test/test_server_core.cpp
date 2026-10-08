#include <tfmini_net/server_core.hpp>

#include <tfmini_net/sample_codec.hpp>

#include "core_helpers.hpp"
#include "net_generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <chrono>
#include <set>
#include <vector>

using namespace std::chrono_literals;
using us = std::chrono::microseconds;
using namespace tfmini_net;
using tfmini_net_test::only_message;
using Actions = std::vector<ServerAction>;

namespace {

constexpr tfmini::FirmwareVersion kSensor{.major = 3, .minor = 0, .patch = 0};

ServerConfig config(std::size_t capacity = 4) {
  return {.capacity = capacity,
          .heartbeat_interval = 1000ms,
          .heartbeat_timeout = 3000ms,
          .first_session = 500,
          .sensor = kSensor};
}

std::vector<std::uint8_t> bytes_of(const ControlMessage& m) { return encode(m); }

// The control messages sent to `to`, in order.
std::vector<ControlMessage> sent_to(const Actions& actions, ConnectionId to) {
  std::vector<ControlMessage> out;
  for (const auto& a : actions) {
    if (const auto* s = std::get_if<SendControl>(&a); s && s->to == to) {
      out.push_back(*only_message(s->bytes));
    }
  }
  return out;
}

std::vector<Sample> samples_to(const Actions& actions, ConnectionId to) {
  std::vector<Sample> out;
  for (const auto& a : actions) {
    if (const auto* s = std::get_if<SendSample>(&a); s && s->to == to) {
      out.push_back(*decode_sample(s->datagram));
    }
  }
  return out;
}

bool closes(const Actions& actions, ConnectionId c) {
  return std::any_of(actions.begin(), actions.end(), [&](const ServerAction& a) {
    const auto* close = std::get_if<Close>(&a);
    return close && close->connection == c;
  });
}

// Connects `c` and joins it with a Hello.
Actions join(ServerCore& server, ConnectionId c, std::uint16_t udp_port, us now) {
  server.connected(c, now);
  return server.received(c, bytes_of(Hello{.version = kProtocolVersion, .udp_port = udp_port}), now);
}

}  // namespace

TEST_CASE("a client that says hello is welcomed with its session and the heartbeat timing") {
  ServerCore server(config());
  const Actions actions = join(server, 1, 6000, us{0});
  const auto replies = sent_to(actions, 1);
  REQUIRE(replies.size() == 1);
  REQUIRE(replies[0] == ControlMessage{Welcome{.session = 500,
                                               .heartbeat_interval = 1000ms,
                                               .heartbeat_timeout = 3000ms,
                                               .sensor = kSensor}});
}

TEST_CASE("a client of another protocol version is rejected and disconnected") {
  ServerCore server(config());
  server.connected(1, us{0});
  const Actions actions = server.received(1, bytes_of(Hello{.version = 99, .udp_port = 1}), us{0});
  REQUIRE(sent_to(actions, 1) ==
          std::vector<ControlMessage>{Reject{RejectReason::unsupported_version}});
  REQUIRE(closes(actions, 1));
}

TEST_CASE("a client beyond the capacity is rejected and disconnected") {
  ServerCore server(config(1));
  join(server, 1, 6000, us{0});
  const Actions actions = join(server, 2, 6001, us{0});
  REQUIRE(sent_to(actions, 2) == std::vector<ControlMessage>{Reject{RejectReason::server_full}});
  REQUIRE(closes(actions, 2));
}

TEST_CASE("each measurement goes to every joined client, numbered in order") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  join(server, 2, 6001, us{0});
  server.connected(3, us{0});  // connected, but never said hello

  const tfmini::Measurement m{.distance = 269, .strength = 5150, .temperature_raw = 2568};
  const Actions first = server.measurement(m, us{10}, us{20});
  const Actions second = server.measurement(m, us{11}, us{21});

  REQUIRE(samples_to(first, 1).size() == 1);
  REQUIRE(samples_to(first, 2).size() == 1);
  REQUIRE(samples_to(first, 3).empty());
  const Sample s1 = samples_to(first, 1)[0];
  REQUIRE(s1 == Sample{.session = 500, .sequence = 0, .device_time_us = 10, .utc_us = 20,
                       .measurement = m});
  REQUIRE(samples_to(second, 1)[0].sequence == 1);
  REQUIRE(samples_to(first, 2)[0].session == 501);

  const auto* to_two = std::get_if<SendSample>(&first[1]);
  REQUIRE(to_two != nullptr);
  REQUIRE(to_two->udp_port == 6001);
}

TEST_CASE("sensor faults are reported to every joined client") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  const Actions actions = server.link_event(tfmini::LinkEvent::silent, 1000ms);
  REQUIRE(sent_to(actions, 1) ==
          std::vector<ControlMessage>{SensorStatus{.event = tfmini::LinkEvent::silent,
                                                   .link_timeout = 1000ms}});
}

TEST_CASE("the server sends heartbeats once per interval") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  REQUIRE(sent_to(server.tick(us{999'999}), 1).empty());
  REQUIRE(sent_to(server.tick(us{1'000'000}), 1) == std::vector<ControlMessage>{Heartbeat{}});
  REQUIRE(sent_to(server.tick(us{1'500'000}), 1).empty());
}

TEST_CASE("a client silent for longer than the timeout is told bye and disconnected") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  server.received(1, bytes_of(Heartbeat{}), us{2'000'000});
  REQUIRE_FALSE(closes(server.tick(us{5'000'000}), 1));
  const Actions actions = server.tick(us{5'000'001});
  REQUIRE(sent_to(actions, 1) == std::vector<ControlMessage>{Bye{}});
  REQUIRE(closes(actions, 1));
  REQUIRE(samples_to(server.measurement({}, us{0}, us{0}), 1).empty());
}

TEST_CASE("a connection that never says hello is disconnected after the timeout") {
  ServerCore server(config());
  server.connected(1, us{0});
  REQUIRE_FALSE(closes(server.tick(us{3'000'000}), 1));
  REQUIRE(closes(server.tick(us{3'000'001}), 1));
}

TEST_CASE("a client that says bye is disconnected and gets no more samples") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  const Actions actions = server.received(1, bytes_of(Bye{}), us{1});
  REQUIRE(sent_to(actions, 1).empty());
  REQUIRE(closes(actions, 1));
  REQUIRE(samples_to(server.measurement({}, us{0}, us{0}), 1).empty());
}

TEST_CASE("a client that sends garbage is disconnected") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  REQUIRE(closes(server.received(1, std::vector<std::uint8_t>{0x01, 0x00, 0x7F}, us{1}), 1));
}

TEST_CASE("a client that says hello twice is disconnected") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  REQUIRE(closes(server.received(1, bytes_of(Hello{.version = kProtocolVersion, .udp_port = 1}),
                                 us{1}),
                 1));
}

TEST_CASE("a dropped connection frees its seat without any action") {
  ServerCore server(config(1));
  join(server, 1, 6000, us{0});
  server.disconnected(1);
  const auto replies = sent_to(join(server, 2, 6001, us{1}), 2);
  REQUIRE(replies.size() == 1);
  REQUIRE(std::holds_alternative<Welcome>(replies[0]));
}

TEST_CASE("nothing is ever sent to a connection after the server closes it") {
  // Events: 0 connect, 1 hello, 2 heartbeat, 3 bye, 4 garbage, 5 tick,
  // 6 measurement, 7 sensor fault, 8 disconnect.  Each event names a
  // connection and advances time.
  rc::prop("closed means silent", [](const std::vector<std::tuple<std::uint8_t, std::uint8_t,
                                                                  std::uint16_t>>& events) {
    ServerCore server(config(2));
    std::set<ConnectionId> closed;
    std::set<ConnectionId> open;
    us now{0};
    for (const auto& [kind, who, step] : events) {
      const ConnectionId c = who % 4;
      now += us{step} * 100;
      Actions actions;
      switch (kind % 9) {
        case 0:
          if (open.contains(c)) continue;
          server.connected(c, now);
          open.insert(c);
          closed.erase(c);  // the socket layer may reuse an id
          break;
        case 1: if (!open.contains(c)) continue;
          actions = server.received(c, bytes_of(Hello{.version = kProtocolVersion, .udp_port = 9}), now);
          break;
        case 2: if (!open.contains(c)) continue;
          actions = server.received(c, bytes_of(Heartbeat{}), now);
          break;
        case 3: if (!open.contains(c)) continue;
          actions = server.received(c, bytes_of(Bye{}), now);
          break;
        case 4: if (!open.contains(c)) continue;
          actions = server.received(c, std::vector<std::uint8_t>{0x01, 0x00, 0x7F}, now);
          break;
        case 5: actions = server.tick(now); break;
        case 6: actions = server.measurement({}, now, now); break;
        case 7: actions = server.link_event(tfmini::LinkEvent::garbled, 1000ms); break;
        case 8: if (!open.contains(c)) continue;
          server.disconnected(c);
          open.erase(c);
          closed.insert(c);
          break;
      }
      for (const auto& a : actions) {
        const ConnectionId target = std::visit(
            [](const auto& action) -> ConnectionId {
              if constexpr (requires { action.to; }) return action.to;
              else return action.connection;
            },
            a);
        RC_ASSERT(!closed.contains(target));
      }
      for (const auto& a : actions) {
        if (const auto* close = std::get_if<Close>(&a)) {
          RC_ASSERT(open.contains(close->connection));  // closed exactly once
          open.erase(close->connection);
          closed.insert(close->connection);
        }
      }
    }
  });
}

TEST_CASE("a connection whose first message is not hello is disconnected") {
  ServerCore server(config());
  server.connected(1, us{0});
  REQUIRE(closes(server.received(1, bytes_of(Heartbeat{}), us{1}), 1));
}

TEST_CASE("bytes from an unknown connection are ignored") {
  ServerCore server(config());
  REQUIRE(server.received(9, bytes_of(Heartbeat{}), us{1}).empty());
}

TEST_CASE("a reused connection id must say hello again") {
  ServerCore server(config());
  join(server, 1, 6000, us{0});
  server.disconnected(1);
  server.connected(1, us{1});
  REQUIRE(samples_to(server.measurement({}, us{0}, us{0}), 1).empty());
}

TEST_CASE("every joined client gets every measurement, numbered from 0 in order") {
  rc::prop("shared sequence", [](std::uint8_t clients_byte, std::uint8_t count,
                                 const tfmini::Measurement& m) {
    const ConnectionId clients = clients_byte % 5;
    ServerCore server(config(4));
    for (ConnectionId c = 0; c < clients; ++c) join(server, c, 6000, us{0});
    const ConnectionId joined = std::min<ConnectionId>(clients, 4);
    std::vector<std::vector<std::uint32_t>> sequences(clients);
    for (std::uint8_t i = 0; i < count; ++i) {
      const Actions actions = server.measurement(m, us{i}, us{i});
      for (ConnectionId c = 0; c < clients; ++c) {
        for (const Sample& s : samples_to(actions, c)) {
          RC_ASSERT(s.measurement == m);
          sequences[c].push_back(s.sequence);
        }
      }
    }
    std::vector<std::uint32_t> expected(count);
    for (std::uint32_t i = 0; i < count; ++i) expected[i] = i;
    for (ConnectionId c = 0; c < clients; ++c) {
      RC_ASSERT(sequences[c] == (c < joined ? expected : std::vector<std::uint32_t>{}));
    }
  });
}
