#pragma once

// The application's flow: find the sensor, then read and supervise it.
//
// The flow never touches hardware. The caller passes in the link to the
// sensor, a clock, and observers that are told what happened; the firmware
// passes the UART, esp_timer, and the console and LED, while the host tests
// pass a scripted fake sensor and a simulated clock.

#include <tfmini/backoff.hpp>
#include <tfmini/frame.hpp>
#include <tfmini/link_monitor.hpp>
#include <tfmini/reply.hpp>
#include <tfmini/stream_decoder.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

namespace sensor_app {

// Bytes requested from the sensor port per read.
inline constexpr std::size_t kReadChunkBytes = 64;

// Both members are required.
struct SensorPort {
  std::function<void(std::span<const std::uint8_t> frame)> send;
  // Must block until a byte arrives or `timeout` passes; returns the bytes
  // received, which occupy the front of `buffer`. The flow relies on the
  // blocking: a read that returns at once with nothing would spin.
  std::function<std::span<const std::uint8_t>(
      std::span<std::uint8_t> buffer, std::chrono::milliseconds timeout)>
      read;
};

using Clock = std::function<std::chrono::microseconds()>;

// What happens while finding the sensor. A member left out of the
// initializer ignores its event; never assign an empty function.
struct HandshakeObserver {
  std::function<void(const tfmini::FirmwareVersion&)> sensor_found =
      [](const tfmini::FirmwareVersion&) {};
  // Attempt `attempt` (1 = the first) got no reply within `waited`.
  std::function<void(unsigned attempt, std::chrono::milliseconds waited)>
      no_reply = [](unsigned, std::chrono::milliseconds) {};
};

// What happens while reading. A member left out of the initializer ignores
// its event; never assign an empty function.
struct SessionObserver {
  std::function<void(const tfmini::Measurement&)> measurement =
      [](const tfmini::Measurement&) {};
  std::function<void(tfmini::LinkEvent)> link_event = [](tfmini::LinkEvent) {};
};

// Asks for the firmware version until the sensor answers, then sets its
// frame rate (without saving it). Attempt n listens for
// retry_delay(backoff, n) before the next request. Never gives up.
tfmini::FirmwareVersion connect(const SensorPort& sensor, const Clock& clock,
                                const HandshakeObserver& observer,
                                const tfmini::BackoffPolicy& backoff,
                                std::uint16_t frame_rate_hz);

// Reads measurements and supervises the link, one read per poll(). The
// link timeout counts from construction.
class Session {
 public:
  Session(SensorPort sensor, Clock clock, SessionObserver observer,
          std::chrono::milliseconds link_timeout,
          std::chrono::milliseconds read_timeout);

  void poll();

 private:
  SensorPort sensor_;
  Clock clock_;
  SessionObserver observer_;
  std::chrono::milliseconds read_timeout_;
  tfmini::StreamDecoder decoder_;
  tfmini::LinkMonitor monitor_;
  std::array<std::uint8_t, kReadChunkBytes> chunk_{};
};

}  // namespace sensor_app
