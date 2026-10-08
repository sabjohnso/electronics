// The real socket layer and both cores, talking over loopback.

#include <tfmini_net_sockets/client_sockets.hpp>
#include <tfmini_net_sockets/server_sockets.hpp>

#include <tfmini_net/control_codec.hpp>
#include <tfmini_net/sample_codec.hpp>

#include <catch2/catch_test_macros.hpp>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <functional>
#include <optional>
#include <vector>

using namespace std::chrono_literals;
using namespace tfmini_net;
using tfmini_net_sockets::ClientSockets;
using tfmini_net_sockets::ServerSockets;

namespace {

std::chrono::microseconds now() {
  return std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now().time_since_epoch());
}

const tfmini::Measurement kMeasurement{.distance = 269, .strength = 5150, .temperature_raw = 2568};

ServerConfig fast_config(std::size_t capacity = 4) {
  return {.capacity = capacity,
          .heartbeat_interval = 50ms,
          .heartbeat_timeout = 200ms,
          .first_session = 900,
          .sensor = {.major = 3, .minor = 0, .patch = 0}};
}

// A server and its core, polled by the test.
struct TestServer {
  ServerCore core;
  ServerSockets sockets;

  explicit TestServer(const ServerConfig& config)
      : core(config), sockets(*ServerSockets::open(0)) {}

  void poll() {
    sockets.poll(core, 0ms, now);
    sockets.carry_out(core, core.tick(now()));
  }
};

// A client and its core; collects everything the core reports.
struct TestClient {
  ClientSockets sockets;
  ClientCore core;
  std::vector<ClientEvent> reports;

  explicit TestClient(std::uint16_t server_port)
      : sockets(*ClientSockets::connect("127.0.0.1", server_port, 0)),
        core(ClientConfig{.udp_port = sockets.udp_port(), .welcome_timeout = 500ms}, now()) {
    keep(sockets.carry_out(core, core.start(now())));
  }

  void poll() {
    keep(sockets.poll(core, 0ms, now));
    keep(sockets.carry_out(core, core.tick(now())));
  }

  void keep(const std::vector<ClientEvent>& more) {
    reports.insert(reports.end(), more.begin(), more.end());
  }

  template <typename T>
  std::vector<T> all() const {
    std::vector<T> out;
    for (const auto& r : reports) {
      if (const auto* x = std::get_if<T>(&r)) out.push_back(*x);
    }
    return out;
  }
};

// Polls `step` until `done` holds or `limit` passes.
bool eventually(const std::function<void()>& step, const std::function<bool()>& done,
                std::chrono::milliseconds limit = 2000ms) {
  const auto deadline = now() + limit;
  while (now() < deadline) {
    step();
    if (done()) return true;
    usleep(1000);
  }
  return false;
}

}  // namespace

TEST_CASE("a client joins and receives measurements by UDP") {
  TestServer server(fast_config());
  TestClient client(server.sockets.port());
  auto both = [&] { server.poll(); client.poll(); };

  REQUIRE(eventually(both, [&] { return !client.all<Joined>().empty(); }));
  REQUIRE(client.all<Joined>()[0].welcome.session == 900);

  server.sockets.carry_out(server.core, server.core.measurement(kMeasurement, 10us, 20us));
  REQUIRE(eventually(both, [&] { return !client.all<SampleArrived>().empty(); }));
  const Sample s = client.all<SampleArrived>()[0].sample;
  REQUIRE(s.measurement == kMeasurement);
  REQUIRE(s.device_time_us == 10);
  REQUIRE(s.utc_us == 20);
}

TEST_CASE("sensor faults reach the client") {
  TestServer server(fast_config());
  TestClient client(server.sockets.port());
  auto both = [&] { server.poll(); client.poll(); };
  REQUIRE(eventually(both, [&] { return !client.all<Joined>().empty(); }));

  server.sockets.carry_out(server.core, server.core.link_event(tfmini::LinkEvent::silent, 1000ms));
  REQUIRE(eventually(both, [&] { return !client.all<StatusReport>().empty(); }));
  REQUIRE(client.all<StatusReport>()[0].event == tfmini::LinkEvent::silent);
}

TEST_CASE("heartbeats keep a session open for longer than the timeout") {
  TestServer server(fast_config());
  TestClient client(server.sockets.port());
  auto both = [&] { server.poll(); client.poll(); };
  REQUIRE(eventually(both, [&] { return !client.all<Joined>().empty(); }));

  eventually(both, [] { return false; }, 600ms);  // three timeouts
  REQUIRE(client.all<ServerLost>().empty());
  REQUIRE(client.all<ServerLeft>().empty());
  server.sockets.carry_out(server.core, server.core.measurement(kMeasurement, 1us, 1us));
  REQUIRE(eventually(both, [&] { return !client.all<SampleArrived>().empty(); }));
}

TEST_CASE("a client that says bye gets no more samples") {
  TestServer server(fast_config());
  TestClient client(server.sockets.port());
  auto both = [&] { server.poll(); client.poll(); };
  REQUIRE(eventually(both, [&] { return !client.all<Joined>().empty(); }));

  client.keep(client.sockets.carry_out(client.core, client.core.stop()));
  REQUIRE(eventually([&] { server.poll(); }, [&] {
    const auto actions = server.core.measurement(kMeasurement, 1us, 1us);
    return actions.empty();
  }));
}

TEST_CASE("the server disconnects a client that stops sending heartbeats") {
  TestServer server(fast_config());
  const int raw = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(server.sockets.port());
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  REQUIRE(connect(raw, reinterpret_cast<sockaddr*>(&address), sizeof address) == 0);
  const auto hello = encode(Hello{.version = kProtocolVersion, .udp_port = 1});
  REQUIRE(send(raw, hello.data(), hello.size(), 0) == static_cast<ssize_t>(hello.size()));

  // Read until the server closes the connection; never send a heartbeat.
  const auto start = now();
  bool closed = false;
  REQUIRE(eventually([&] { server.poll(); }, [&] {
    std::uint8_t buffer[256];
    const ssize_t n = recv(raw, buffer, sizeof buffer, MSG_DONTWAIT);
    closed = n == 0;
    return closed;
  }));
  REQUIRE(now() - start >= 200ms);
  close(raw);
}

TEST_CASE("a client reports the server lost when the server stops answering") {
  std::optional<TestServer> server(std::in_place, fast_config());
  TestClient client(server->sockets.port());
  REQUIRE(eventually([&] { server->poll(); client.poll(); },
                     [&] { return !client.all<Joined>().empty(); }));

  // The server stays up but stops polling, so it sends no heartbeats.
  REQUIRE(eventually([&] { client.poll(); }, [&] { return !client.all<ServerLost>().empty(); }));
  REQUIRE_FALSE(client.sockets.connected());
}

TEST_CASE("a client beyond the capacity is rejected") {
  TestServer server(fast_config(1));
  TestClient first(server.sockets.port());
  TestClient second(server.sockets.port());
  auto all = [&] { server.poll(); first.poll(); second.poll(); };
  REQUIRE(eventually(all, [&] { return !second.all<Rejected>().empty(); }));
  REQUIRE(second.all<Rejected>()[0].reason == RejectReason::server_full);
  REQUIRE(first.all<Rejected>().empty());
}

TEST_CASE("connecting to a port nobody listens on fails") {
  std::uint16_t port;
  {
    const auto server = ServerSockets::open(0);
    port = server->port();
  }
  REQUIRE_FALSE(ClientSockets::connect("127.0.0.1", port, 0).has_value());
}

TEST_CASE("an unknown host fails") {
  REQUIRE_FALSE(ClientSockets::connect("no-such-host.invalid", 5000, 0).has_value());
}

TEST_CASE("a port already in use cannot be opened") {
  const auto first = ServerSockets::open(0);
  REQUIRE(first.has_value());
  REQUIRE_FALSE(ServerSockets::open(first->port()).has_value());
}

TEST_CASE("a client that drops its connection without bye frees its seat") {
  TestServer server(fast_config(1));
  {
    TestClient first(server.sockets.port());
    REQUIRE(eventually([&] { server.poll(); first.poll(); },
                       [&] { return !first.all<Joined>().empty(); }));
  }  // the client's sockets close here, with no bye
  TestClient second(server.sockets.port());
  REQUIRE(eventually([&] { server.poll(); second.poll(); },
                     [&] { return !second.all<Joined>().empty(); }, 150ms));
}

TEST_CASE("the client ignores samples from any address but the server's") {
  TestServer server(fast_config());
  TestClient client(server.sockets.port());
  auto both = [&] { server.poll(); client.poll(); };
  REQUIRE(eventually(both, [&] { return !client.all<Joined>().empty(); }));
  const std::uint32_t session = client.all<Joined>()[0].welcome.session;

  // Another loopback address stands in for a foreign host.
  const int foreign = socket(AF_INET, SOCK_DGRAM, 0);
  sockaddr_in from{};
  from.sin_family = AF_INET;
  from.sin_addr.s_addr = inet_addr("127.0.0.2");
  REQUIRE(bind(foreign, reinterpret_cast<sockaddr*>(&from), sizeof from) == 0);
  sockaddr_in to{};
  to.sin_family = AF_INET;
  to.sin_port = htons(client.sockets.udp_port());
  to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  const auto datagram = encode(Sample{.session = session, .sequence = 0, .device_time_us = 0,
                                      .utc_us = 0, .measurement = kMeasurement});
  REQUIRE(sendto(foreign, datagram.data(), datagram.size(), 0, reinterpret_cast<sockaddr*>(&to),
                 sizeof to) == static_cast<ssize_t>(datagram.size()));

  eventually(both, [] { return false; }, 100ms);
  REQUIRE(client.all<SampleArrived>().empty());
  close(foreign);
}

TEST_CASE("a failed send reports the server lost before the heartbeat timeout") {
  ServerConfig config = fast_config();
  config.heartbeat_timeout = 1000ms;
  std::optional<TestServer> server(std::in_place, config);
  TestClient client(server->sockets.port());
  REQUIRE(eventually([&] { server->poll(); client.poll(); },
                     [&] { return !client.all<Joined>().empty(); }));

  server.reset();  // closes the connection; the client never reads, so only sends notice
  // Heartbeats go out every 50 ms; the second send after the close fails.
  // The 1000 ms heartbeat timeout would also report the loss, so finish sooner.
  REQUIRE(eventually(
      [&] { client.keep(client.sockets.carry_out(client.core, client.core.tick(now()))); },
      [&] { return !client.all<ServerLost>().empty(); }, 500ms));
  REQUIRE_FALSE(client.sockets.connected());
}
