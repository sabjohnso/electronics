#pragma once

// The client's side of the protocol, with no sockets and no clock.
//
// The client's program connects the TCP socket, binds the UDP socket, and
// then reports what happens.  Each call returns a ClientStep: commands for
// the socket layer, and events to show the person using the client.

#include <tfmini_net/control_codec.hpp>
#include <tfmini_net/liveness.hpp>
#include <tfmini_net/messages.hpp>

#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace tfmini_net {

struct ClientConfig {
  std::uint16_t udp_port;                  // where samples should arrive
  std::chrono::milliseconds welcome_timeout;  // how long to wait for Welcome
};

// Commands.  Write `bytes` to the TCP connection.
struct ClientSend {
  std::vector<std::uint8_t> bytes;
};

// Close the TCP connection; the core accepts nothing more.
struct Disconnect {};

using ClientCommand = std::variant<ClientSend, Disconnect>;

// Events.
struct Joined {
  Welcome welcome;
};
struct Rejected {
  RejectReason reason;
};
struct StatusReport {
  tfmini::LinkEvent event;
  std::chrono::milliseconds link_timeout;
};
// `missed` counts the samples skipped since the previous one.
struct SampleArrived {
  Sample sample;
  std::uint32_t missed;
};
struct ServerLost {};   // no Welcome, or no heartbeat, in time
struct ServerLeft {};   // the server said Bye
struct ProtocolError {};

using ClientEvent = std::variant<Joined, Rejected, StatusReport, SampleArrived,
                                 ServerLost, ServerLeft, ProtocolError>;

// Carry out the commands in order; show the events in order.
struct ClientStep {
  std::vector<ClientCommand> commands;
  std::vector<ClientEvent> events;
};

class ClientCore {
 public:
  ClientCore(const ClientConfig& config, std::chrono::microseconds now);

  // Call once, right after the TCP connection opens.
  ClientStep start(std::chrono::microseconds now);

  ClientStep received(std::span<const std::uint8_t> bytes,
                      std::chrono::microseconds now);

  // A sample is delivered when it belongs to this session and is newer than
  // the last one delivered.  Sequence numbers wrap at 2^32, so "newer"
  // means less than 2^31 ahead.
  ClientStep datagram(std::span<const std::uint8_t> bytes,
                      std::chrono::microseconds now);

  // Sends a due heartbeat, or gives up on a silent server.
  ClientStep tick(std::chrono::microseconds now);

  // The TCP connection closed or failed without a Bye.
  ClientStep connection_lost();

  // Leaves the session politely.
  ClientStep stop();

 private:
  enum class State { waiting, joined, disconnected };

  void handle(const ControlMessage& message, std::chrono::microseconds now,
              ClientStep& out);
  // Reports `why` and disconnects.
  void end(ClientEvent why, ClientStep& out);

  ClientConfig config_;
  State state_ = State::waiting;
  ControlDecoder decoder_;
  PeerWatch server_;
  std::optional<HeartbeatTimer> heartbeat_;
  std::uint32_t session_ = 0;
  std::optional<std::uint32_t> last_sequence_;
};

}  // namespace tfmini_net
