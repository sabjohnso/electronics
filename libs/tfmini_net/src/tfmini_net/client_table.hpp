#pragma once

// The server's list of joined clients.  A client joins with the UDP port
// it wants samples on, stays while it is heard from within the timeout,
// and goes when it leaves or expires.

#include <tfmini_net/liveness.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace tfmini_net {

// Names one TCP connection; the socket layer chooses the values.
using ConnectionId = std::uint32_t;

struct Client {
  ConnectionId connection;
  std::uint32_t session;
  std::uint16_t udp_port;
  PeerWatch watch;
};

class ClientTable {
 public:
  // Sessions are numbered from `first_session` upward, so a server that
  // starts from a random number rarely reuses a session of an earlier run.
  ClientTable(std::size_t capacity, std::chrono::microseconds timeout,
              std::uint32_t first_session);

  // The new client's session, or nothing when the table is full.
  std::optional<std::uint32_t> join(ConnectionId connection,
                                    std::uint16_t udp_port,
                                    std::chrono::microseconds now);

  void heard(ConnectionId connection, std::chrono::microseconds now);
  void leave(ConnectionId connection);

  // Removes the clients silent for longer than the timeout and returns
  // their connections.
  std::vector<ConnectionId> expire(std::chrono::microseconds now);

  std::span<const Client> clients() const { return clients_; }

 private:
  std::size_t capacity_;
  std::chrono::microseconds timeout_;
  std::uint32_t next_session_;
  std::vector<Client> clients_;
};

}  // namespace tfmini_net
