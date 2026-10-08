#pragma once

// The server's sockets: a TCP listener, one TCP connection per client, and
// one UDP socket that sends every sample.  Single-threaded: one task polls
// it and carries out the core's actions.

#include <tfmini_net/server_core.hpp>

#include <netinet/in.h>
#include <sys/socket.h>

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <vector>

namespace tfmini_net_sockets {

using Clock = std::function<std::chrono::microseconds()>;

class ServerSockets {
 public:
  // Listens on `tcp_port` (0 picks a free port).  Nothing if a socket
  // cannot be opened.
  static std::optional<ServerSockets> open(std::uint16_t tcp_port);

  ServerSockets(ServerSockets&& other) noexcept;
  ServerSockets& operator=(ServerSockets&&) = delete;
  ServerSockets(const ServerSockets&) = delete;
  ~ServerSockets();

  std::uint16_t port() const;

  // Waits up to `timeout` for a new connection or incoming bytes, reports
  // each to `core`, and carries out what the core answers.
  void poll(tfmini_net::ServerCore& core, std::chrono::milliseconds timeout,
            const Clock& clock);

  // A connection whose send fails is closed and reported to `core` as
  // disconnected.
  void carry_out(tfmini_net::ServerCore& core,
                 const std::vector<tfmini_net::ServerAction>& actions);

 private:
  struct Peer {
    int fd;
    sockaddr_in address;
  };

  ServerSockets(int listener, int udp);
  void accept_one(tfmini_net::ServerCore& core, const Clock& clock);
  void read_from(tfmini_net::ServerCore& core, tfmini_net::ConnectionId id,
                 const Clock& clock);
  void drop(tfmini_net::ServerCore& core, tfmini_net::ConnectionId id);

  int listener_;
  int udp_;
  std::map<tfmini_net::ConnectionId, Peer> peers_;
  tfmini_net::ConnectionId next_id_ = 1;
};

}  // namespace tfmini_net_sockets
