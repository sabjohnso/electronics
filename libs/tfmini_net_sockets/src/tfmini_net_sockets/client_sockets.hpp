#pragma once

// The client's sockets: one TCP connection to the server and one UDP
// socket that receives samples.

#include <tfmini_net/client_core.hpp>

#include <netinet/in.h>
#include <sys/socket.h>

#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace tfmini_net_sockets {

using Clock = std::function<std::chrono::microseconds()>;

class ClientSockets {
 public:
  // Connects to `host`:`tcp_port` and binds UDP `udp_port` (0 picks a free
  // port).  Nothing if the host is unknown or a socket cannot be opened.
  static std::optional<ClientSockets> connect(const std::string& host,
                                              std::uint16_t tcp_port,
                                              std::uint16_t udp_port);

  ClientSockets(ClientSockets&& other) noexcept;
  ClientSockets& operator=(ClientSockets&&) = delete;
  ClientSockets(const ClientSockets&) = delete;
  ~ClientSockets();

  std::uint16_t udp_port() const;
  bool connected() const { return tcp_ >= 0; }

  // Waits up to `timeout` for control bytes or a sample, reports them to
  // `core`, carries out its commands, and returns its events.
  std::vector<tfmini_net::ClientEvent> poll(tfmini_net::ClientCore& core,
                                            std::chrono::milliseconds timeout,
                                            const Clock& clock);

  // Carries out the step's commands and returns its events.  A send that
  // fails closes the connection and is reported to `core` as lost, so the
  // events then include the core's ServerLost.
  std::vector<tfmini_net::ClientEvent> carry_out(tfmini_net::ClientCore& core,
                                                 const tfmini_net::ClientStep& step);

 private:
  ClientSockets(int tcp, int udp, sockaddr_in server);
  void close_tcp();

  int tcp_;
  int udp_;
  sockaddr_in server_;
};

}  // namespace tfmini_net_sockets
