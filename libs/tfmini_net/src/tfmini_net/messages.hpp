#pragma once

// What a TFMini-S server and its clients say to each other.
//
// Control messages travel over a TCP connection, which is the session: the
// client says Hello, the server answers Welcome or Reject, both sides then
// send Heartbeats, the server reports sensor faults, and either side ends
// the session with Bye.  Samples travel over UDP, one measurement per
// datagram, to the UDP port the client named in its Hello.

#include <tfmini/frame.hpp>
#include <tfmini/link_monitor.hpp>
#include <tfmini/reply.hpp>

#include <chrono>
#include <cstdint>
#include <variant>

namespace tfmini_net {

inline constexpr std::uint8_t kProtocolVersion = 1;

struct Hello {
  std::uint8_t version;
  std::uint16_t udp_port;
  friend bool operator==(const Hello&, const Hello&) = default;
};

// Both durations travel as 32-bit millisecond counts.
struct Welcome {
  std::uint32_t session;
  std::chrono::milliseconds heartbeat_interval;
  std::chrono::milliseconds heartbeat_timeout;
  tfmini::FirmwareVersion sensor;
  friend bool operator==(const Welcome&, const Welcome&) = default;
};

enum class RejectReason { server_full, unsupported_version };

struct Reject {
  RejectReason reason;
  friend bool operator==(const Reject&, const Reject&) = default;
};

struct Heartbeat {
  friend bool operator==(const Heartbeat&, const Heartbeat&) = default;
};

// `link_timeout` is the server's link timeout, which the fault exceeded;
// it travels as a 32-bit millisecond count.
struct SensorStatus {
  tfmini::LinkEvent event;
  std::chrono::milliseconds link_timeout;
  friend bool operator==(const SensorStatus&, const SensorStatus&) = default;
};

struct Bye {
  friend bool operator==(const Bye&, const Bye&) = default;
};

using ControlMessage =
    std::variant<Hello, Welcome, Reject, Heartbeat, SensorStatus, Bye>;

// One measurement, stamped when the server decoded it.  utc_us is 0 until
// the server's clock has been set from the network.
struct Sample {
  std::uint32_t session;
  std::uint32_t sequence;
  std::uint64_t device_time_us;  // since the server booted
  std::uint64_t utc_us;          // since 1970-01-01T00:00:00Z
  tfmini::Measurement measurement;
  friend bool operator==(const Sample&, const Sample&) = default;
};

}  // namespace tfmini_net
