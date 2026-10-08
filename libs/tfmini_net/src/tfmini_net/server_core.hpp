#pragma once

// The server's side of the protocol, with no sockets and no clock.
//
// The socket layer reports what happened (a connection opened, bytes
// arrived, a connection dropped, time passed) and the firmware reports
// measurements and sensor faults.  Each call returns the actions the
// socket layer must carry out, in order.

#include <tfmini_net/client_table.hpp>
#include <tfmini_net/control_codec.hpp>
#include <tfmini_net/liveness.hpp>
#include <tfmini_net/messages.hpp>
#include <tfmini_net/sample_codec.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace tfmini_net {

struct ServerConfig {
  std::size_t capacity;
  std::chrono::milliseconds heartbeat_interval;
  std::chrono::milliseconds heartbeat_timeout;
  std::uint32_t first_session;
  tfmini::FirmwareVersion sensor;
};

// Write `bytes` to the TCP connection `to`.
struct SendControl {
  ConnectionId to;
  std::vector<std::uint8_t> bytes;
};

// Send `datagram` by UDP to `udp_port` at the address of connection `to`.
struct SendSample {
  ConnectionId to;
  std::uint16_t udp_port;
  SampleDatagram datagram;
};

// Close the TCP connection; the core has already forgotten it.
struct Close {
  ConnectionId connection;
};

using ServerAction = std::variant<SendControl, SendSample, Close>;

class ServerCore {
 public:
  explicit ServerCore(const ServerConfig& config);

  // A new connection must say Hello within the heartbeat timeout.  An id
  // may be reused once its connection has closed.
  std::vector<ServerAction> connected(ConnectionId c,
                                      std::chrono::microseconds now);
  std::vector<ServerAction> received(ConnectionId c,
                                     std::span<const std::uint8_t> bytes,
                                     std::chrono::microseconds now);
  // The peer closed the connection or it failed.  Needs no action.
  void disconnected(ConnectionId c);

  // Sends due heartbeats and drops silent connections.
  std::vector<ServerAction> tick(std::chrono::microseconds now);

  std::vector<ServerAction> measurement(const tfmini::Measurement& m,
                                        std::chrono::microseconds device_time,
                                        std::chrono::microseconds utc);
  // `link_timeout` is the timeout the sensor link exceeded.
  std::vector<ServerAction> link_event(tfmini::LinkEvent event,
                                       std::chrono::milliseconds link_timeout);

 private:
  // A connection is pending until its Hello is accepted; the client table
  // then watches it instead.
  struct Connection {
    ControlDecoder decoder;
    std::optional<PeerWatch> pending;
  };

  void handle(ConnectionId c, const ControlMessage& message,
              std::chrono::microseconds now, std::vector<ServerAction>& out);
  void welcome(ConnectionId c, const Hello& hello,
               std::chrono::microseconds now, std::vector<ServerAction>& out);
  void close(ConnectionId c, std::vector<ServerAction>& out);
  void forget(ConnectionId c);
  void to_all_clients(const ControlMessage& message,
                      std::vector<ServerAction>& out) const;

  ServerConfig config_;
  ClientTable table_;
  HeartbeatTimer heartbeat_;
  std::map<ConnectionId, Connection> connections_;
  std::uint32_t sequence_ = 0;
};

}  // namespace tfmini_net
