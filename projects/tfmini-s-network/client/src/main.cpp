// tfmini-client: joins a tfmini-s-network server and prints its samples
// and sensor faults until interrupted, reconnecting when the server is
// lost.
//
// Usage: tfmini-client <host> [tcp-port]

#include <tfmini/backoff.hpp>
#include <tfmini_net/client_core.hpp>
#include <tfmini_net_sockets/client_sockets.hpp>

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "display.hpp"
#include "session_outcome.hpp"

namespace {

using namespace std::chrono_literals;
using namespace tfmini_net;

constexpr std::uint16_t kDefaultPort = 5000;
constexpr std::chrono::milliseconds kWelcomeTimeout = 3000ms;
constexpr std::chrono::milliseconds kPollTimeout = 100ms;
constexpr tfmini::BackoffPolicy kReconnect{.initial = 500ms, .factor = 2, .cap = 10'000ms};

volatile std::sig_atomic_t stopping = 0;

void on_interrupt(int) { stopping = 1; }

std::chrono::microseconds steady_now() {
  return std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now().time_since_epoch());
}

std::chrono::microseconds utc_now() {
  return std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::system_clock::now().time_since_epoch());
}

void print(const std::vector<ClientEvent>& events) {
  const auto now = utc_now();
  for (const ClientEvent& event : events) {
    for (const std::string& line : display::lines(event, now)) std::cout << line << '\n';
  }
  std::cout.flush();
}

// One session: from connecting until the connection ends.
session_outcome::Outcome run_session(tfmini_net_sockets::ClientSockets& sockets) {
  session_outcome::Outcome outcome;
  ClientCore core({.udp_port = sockets.udp_port(), .welcome_timeout = kWelcomeTimeout},
                  steady_now());
  // Every batch of events is both shown and folded into the outcome.
  auto handle = [&](const std::vector<ClientEvent>& events) {
    outcome = session_outcome::after(outcome, events);
    print(events);
  };
  handle(sockets.carry_out(core, core.start(steady_now())));
  while (sockets.connected()) {
    if (stopping) {
      handle(sockets.carry_out(core, core.stop()));
      break;
    }
    handle(sockets.poll(core, kPollTimeout, steady_now));
    handle(sockets.carry_out(core, core.tick(steady_now())));
  }
  return outcome;
}

// Sleeps for `delay`, waking early when interrupted.
void wait(std::chrono::milliseconds delay) {
  const auto until = std::chrono::steady_clock::now() + delay;
  while (!stopping && std::chrono::steady_clock::now() < until) {
    std::this_thread::sleep_for(kPollTimeout);
  }
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2 || argc > 3) {
    std::cerr << "usage: " << argv[0] << " <host> [tcp-port]\n";
    return 2;
  }
  const std::string host = argv[1];
  const auto port = static_cast<std::uint16_t>(argc == 3 ? std::atoi(argv[2]) : kDefaultPort);
  std::signal(SIGINT, on_interrupt);
  std::signal(SIGTERM, on_interrupt);

  unsigned attempt = 0;
  while (!stopping) {
    auto sockets = tfmini_net_sockets::ClientSockets::connect(host, port, 0);
    session_outcome::Outcome outcome;
    if (sockets) {
      outcome = run_session(*sockets);
    } else {
      std::cout << "E " << display::utc(utc_now()) << "  cannot connect to " << host << ":"
                << port << std::endl;
    }
    if (!session_outcome::should_retry(outcome)) return 1;
    attempt = session_outcome::next_attempt(outcome, attempt);
    if (!stopping) wait(tfmini::retry_delay(kReconnect, attempt));
  }
  return 0;
}
