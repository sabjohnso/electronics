#include <tfmini_net/client_core.hpp>

#include <tfmini_net/sample_codec.hpp>

#include "core_helpers.hpp"
#include "net_generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <optional>
#include <tuple>
#include <type_traits>
#include <chrono>
#include <vector>

using namespace std::chrono_literals;
using us = std::chrono::microseconds;
using namespace tfmini_net;
using tfmini_net_test::only_message;
using Actions = ClientStep;

namespace {

constexpr ClientConfig kConfig{.udp_port = 6000, .welcome_timeout = 2000ms};

const Welcome kWelcome{.session = 77,
                       .heartbeat_interval = 1000ms,
                       .heartbeat_timeout = 3000ms,
                       .sensor = {.major = 3, .minor = 0, .patch = 0}};

std::vector<ControlMessage> sent(const ClientStep& step) {
  std::vector<ControlMessage> out;
  for (const auto& c : step.commands) {
    if (const auto* s = std::get_if<ClientSend>(&c)) out.push_back(*only_message(s->bytes));
  }
  return out;
}

// The events of type T.
template <typename T>
std::vector<T> all(const ClientStep& step) {
  std::vector<T> out;
  for (const auto& e : step.events) {
    if (const auto* x = std::get_if<T>(&e)) out.push_back(*x);
  }
  return out;
}

template <typename T>
bool has(const ClientStep& step) {
  if constexpr (std::is_same_v<T, Disconnect>) {
    return std::any_of(step.commands.begin(), step.commands.end(), [](const auto& c) {
      return std::holds_alternative<Disconnect>(c);
    });
  } else {
    return !all<T>(step).empty();
  }
}

bool empty(const ClientStep& step) { return step.commands.empty() && step.events.empty(); }

// A client that has said hello and been welcomed at time 0.
ClientCore joined_client() {
  ClientCore client(kConfig, us{0});
  client.start(us{0});
  client.received(encode(kWelcome), us{0});
  return client;
}

Sample sample(std::uint32_t session, std::uint32_t sequence) {
  return {.session = session,
          .sequence = sequence,
          .device_time_us = 5,
          .utc_us = 6,
          .measurement = {.distance = 1, .strength = 200, .temperature_raw = 2048}};
}

}  // namespace

TEST_CASE("the client opens with hello, naming its UDP port") {
  ClientCore client(kConfig, us{0});
  REQUIRE(sent(client.start(us{0})) ==
          std::vector<ControlMessage>{Hello{.version = kProtocolVersion, .udp_port = 6000}});
}

TEST_CASE("a welcome reports that the client joined") {
  ClientCore client(kConfig, us{0});
  client.start(us{0});
  const Actions actions = client.received(encode(kWelcome), us{0});
  REQUIRE(all<Joined>(actions).size() == 1);
  REQUIRE(all<Joined>(actions)[0].welcome == kWelcome);
}

TEST_CASE("a rejection is reported and ends the connection") {
  ClientCore client(kConfig, us{0});
  client.start(us{0});
  const Actions actions = client.received(encode(Reject{RejectReason::server_full}), us{0});
  REQUIRE(all<Rejected>(actions).size() == 1);
  REQUIRE(all<Rejected>(actions)[0].reason == RejectReason::server_full);
  REQUIRE(has<Disconnect>(actions));
}

TEST_CASE("no welcome within the welcome timeout means the server is lost") {
  ClientCore client(kConfig, us{0});
  client.start(us{0});
  REQUIRE_FALSE(has<ServerLost>(client.tick(us{2'000'000})));
  const Actions actions = client.tick(us{2'000'001});
  REQUIRE(has<ServerLost>(actions));
  REQUIRE(has<Disconnect>(actions));
}

TEST_CASE("a joined client sends heartbeats at the interval the server announced") {
  ClientCore client = joined_client();
  REQUIRE(sent(client.tick(us{999'999})).empty());
  REQUIRE(sent(client.tick(us{1'000'000})) == std::vector<ControlMessage>{Heartbeat{}});
  REQUIRE(sent(client.tick(us{1'000'001})).empty());
}

TEST_CASE("a server silent for longer than its timeout is lost") {
  ClientCore client = joined_client();
  client.received(encode(Heartbeat{}), us{1'000'000});
  REQUIRE_FALSE(has<ServerLost>(client.tick(us{4'000'000})));
  const Actions actions = client.tick(us{4'000'001});
  REQUIRE(has<ServerLost>(actions));
  REQUIRE(has<Disconnect>(actions));
}

TEST_CASE("a bye from the server is reported and ends the connection") {
  ClientCore client = joined_client();
  const Actions actions = client.received(encode(Bye{}), us{1});
  REQUIRE(has<ServerLeft>(actions));
  REQUIRE(has<Disconnect>(actions));
}

TEST_CASE("a connection dropped without bye means the server is lost") {
  ClientCore client = joined_client();
  const Actions actions = client.connection_lost();
  REQUIRE(has<ServerLost>(actions));
  REQUIRE(has<Disconnect>(actions));
  REQUIRE(empty(client.connection_lost()));
}

TEST_CASE("stopping says bye and ends the connection") {
  ClientCore client = joined_client();
  const Actions actions = client.stop();
  REQUIRE(sent(actions) == std::vector<ControlMessage>{Bye{}});
  REQUIRE(has<Disconnect>(actions));
}

TEST_CASE("sensor faults from the server are reported") {
  ClientCore client = joined_client();
  const Actions actions = client.received(
      encode(SensorStatus{.event = tfmini::LinkEvent::garbled, .link_timeout = 1000ms}), us{1});
  REQUIRE(all<StatusReport>(actions).size() == 1);
  REQUIRE(all<StatusReport>(actions)[0].event == tfmini::LinkEvent::garbled);
  REQUIRE(all<StatusReport>(actions)[0].link_timeout == 1000ms);
}

TEST_CASE("a garbled control stream ends the connection") {
  ClientCore client = joined_client();
  const Actions actions = client.received(std::vector<std::uint8_t>{0x01, 0x00, 0x7F}, us{1});
  REQUIRE(has<ProtocolError>(actions));
  REQUIRE(has<Disconnect>(actions));
}

TEST_CASE("samples of the current session are delivered") {
  ClientCore client = joined_client();
  const Actions actions = client.datagram(encode(sample(77, 0)), us{1});
  REQUIRE(all<SampleArrived>(actions).size() == 1);
  REQUIRE(all<SampleArrived>(actions)[0].sample == sample(77, 0));
  REQUIRE(all<SampleArrived>(actions)[0].missed == 0);
}

TEST_CASE("samples of another session, or before the welcome, are dropped") {
  ClientCore client(kConfig, us{0});
  client.start(us{0});
  REQUIRE(empty(client.datagram(encode(sample(77, 0)), us{1})));
  client.received(encode(kWelcome), us{1});
  REQUIRE(empty(client.datagram(encode(sample(78, 0)), us{1})));
  REQUIRE(empty(client.datagram(std::vector<std::uint8_t>{1, 2, 3}, us{1})));
}

TEST_CASE("a gap in the sequence counts the samples missed") {
  rc::prop("missed == gap", [](std::uint32_t first, std::uint16_t gap) {
    ClientCore client = joined_client();
    client.datagram(encode(sample(77, first)), us{1});
    const std::uint32_t next = first + 1 + gap;
    const auto arrived = all<SampleArrived>(client.datagram(encode(sample(77, next)), us{2}));
    RC_ASSERT(arrived.size() == 1u);
    RC_ASSERT(arrived[0].missed == gap);
  });
}

TEST_CASE("a sample older than the last one is dropped") {
  ClientCore client = joined_client();
  client.datagram(encode(sample(77, 10)), us{1});
  REQUIRE(empty(client.datagram(encode(sample(77, 9)), us{2})));
  REQUIRE(empty(client.datagram(encode(sample(77, 10)), us{2})));
}

TEST_CASE("a disconnected client does nothing more") {
  rc::prop("silent after disconnect", [](const std::vector<ControlMessage>& later,
                                         std::uint32_t when) {
    ClientCore client = joined_client();
    client.stop();
    for (const auto& m : later) RC_ASSERT(empty(client.received(encode(m), us{when})));
    RC_ASSERT(empty(client.tick(us{when})));
    RC_ASSERT(empty(client.datagram(encode(sample(77, 1)), us{when})));
  });
}

TEST_CASE("samples are delivered in order, each counting the samples skipped before it") {
  // Sequence numbers wrap at 2^32; a sample is newer when it is less than
  // 2^31 ahead of the last one delivered.
  rc::prop("delivery matches a model", [](std::uint32_t first,
                                          const std::vector<std::int16_t>& steps) {
    ClientCore client = joined_client();
    std::optional<std::uint32_t> last;
    std::uint32_t sequence = first;
    for (std::size_t i = 0; i <= steps.size(); ++i) {
      if (i > 0) sequence += static_cast<std::uint32_t>(static_cast<std::int32_t>(steps[i - 1]));
      const auto arrived = all<SampleArrived>(client.datagram(encode(sample(77, sequence)), us{1}));
      const bool newer = !last || static_cast<std::int32_t>(sequence - *last) > 0;
      RC_ASSERT(arrived.size() == (newer ? 1u : 0u));
      if (newer) {
        RC_ASSERT(arrived[0].missed == (last ? sequence - *last - 1 : 0u));
        last = sequence;
      }
    }
  });
}

TEST_CASE("before the welcome, any message but welcome or reject is a protocol error") {
  ClientCore client(kConfig, us{0});
  client.start(us{0});
  const auto step = client.received(encode(Heartbeat{}), us{1});
  REQUIRE(has<ProtocolError>(step));
  REQUIRE(has<Disconnect>(step));
}

TEST_CASE("after the welcome, a second welcome is a protocol error") {
  ClientCore client = joined_client();
  const auto step = client.received(encode(kWelcome), us{1});
  REQUIRE(has<ProtocolError>(step));
  REQUIRE(has<Disconnect>(step));
}

TEST_CASE("a client disconnects at most once, whatever happens") {
  // Events: 0 control message, 1 noise, 2 datagram, 3 tick, 4 lost, 5 stop.
  rc::prop("one disconnect", [](const std::vector<std::tuple<std::uint8_t, ControlMessage,
                                                             std::uint16_t>>& events) {
    ClientCore client(kConfig, us{0});
    client.start(us{0});
    us now{0};
    int disconnects = 0;
    for (const auto& [kind, message, step] : events) {
      now += us{step} * 100;
      ClientStep result;
      switch (kind % 6) {
        case 0: result = client.received(encode(message), now); break;
        case 1: result = client.received(std::vector<std::uint8_t>{0x01, 0x00, 0x7F}, now); break;
        case 2: result = client.datagram(encode(sample(77, step)), now); break;
        case 3: result = client.tick(now); break;
        case 4: result = client.connection_lost(); break;
        case 5: result = client.stop(); break;
      }
      if (disconnects > 0) RC_ASSERT(empty(result));
      if (has<Disconnect>(result)) ++disconnects;
    }
    RC_ASSERT(disconnects <= 1);
  });
}

TEST_CASE("sequence numbers compare across the 32-bit wrap") {
  ClientCore client = joined_client();
  REQUIRE(all<SampleArrived>(client.datagram(encode(sample(77, 0xFFFFFFFF)), us{1})).size() == 1);
  const auto wrapped = all<SampleArrived>(client.datagram(encode(sample(77, 0)), us{1}));
  REQUIRE(wrapped.size() == 1);
  REQUIRE(wrapped[0].missed == 0);
  // Up to 2^31 - 1 ahead is newer; exactly 2^31 ahead is not.
  REQUIRE(all<SampleArrived>(client.datagram(encode(sample(77, 0x7FFFFFFF)), us{1})).size() == 1);
  REQUIRE(empty(client.datagram(encode(sample(77, 0xFFFFFFFF)), us{1})));
}
