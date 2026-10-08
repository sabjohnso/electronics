#include <tfmini_net_sockets/client_sockets.hpp>

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <span>

#include "socket_util.hpp"

namespace tfmini_net_sockets {

using namespace tfmini_net;

namespace {

constexpr std::size_t kReadBytes = 256;

std::optional<sockaddr_in> resolve(const std::string& host, std::uint16_t port) {
  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  addrinfo* found = nullptr;
  if (::getaddrinfo(host.c_str(), nullptr, &hints, &found) != 0 || found == nullptr) {
    return std::nullopt;
  }
  sockaddr_in address = *reinterpret_cast<sockaddr_in*>(found->ai_addr);
  ::freeaddrinfo(found);
  address.sin_port = htons(port);
  return address;
}

int open_udp(std::uint16_t port) {
  const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) return -1;
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = htonl(INADDR_ANY);
  if (::bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) != 0) {
    ::close(fd);
    return -1;
  }
  return fd;
}

}  // namespace

std::optional<ClientSockets> ClientSockets::connect(const std::string& host,
                                                    std::uint16_t tcp_port,
                                                    std::uint16_t udp_port) {
  const auto server = resolve(host, tcp_port);
  if (!server) return std::nullopt;
  const int tcp = ::socket(AF_INET, SOCK_STREAM, 0);
  if (tcp < 0) return std::nullopt;
  if (::connect(tcp, reinterpret_cast<const sockaddr*>(&*server), sizeof *server) != 0) {
    ::close(tcp);
    return std::nullopt;
  }
  const int udp = open_udp(udp_port);
  if (udp < 0) {
    ::close(tcp);
    return std::nullopt;
  }
  return ClientSockets(tcp, udp, *server);
}

ClientSockets::ClientSockets(int tcp, int udp, sockaddr_in server)
    : tcp_(tcp), udp_(udp), server_(server) {}

ClientSockets::ClientSockets(ClientSockets&& other) noexcept
    : tcp_(other.tcp_), udp_(other.udp_), server_(other.server_) {
  other.tcp_ = -1;
  other.udp_ = -1;
}

ClientSockets::~ClientSockets() {
  close_tcp();
  if (udp_ >= 0) ::close(udp_);
}

std::uint16_t ClientSockets::udp_port() const {
  sockaddr_in address{};
  socklen_t size = sizeof address;
  ::getsockname(udp_, reinterpret_cast<sockaddr*>(&address), &size);
  return ntohs(address.sin_port);
}

std::vector<ClientEvent> ClientSockets::poll(ClientCore& core,
                                             std::chrono::milliseconds timeout,
                                             const Clock& clock) {
  std::vector<ClientEvent> reports;
  fd_set readable;
  FD_ZERO(&readable);
  FD_SET(udp_, &readable);
  int highest = udp_;
  if (connected()) {
    FD_SET(tcp_, &readable);
    highest = std::max(highest, tcp_);
  }
  timeval wait = detail::to_timeval(timeout);
  if (::select(highest + 1, &readable, nullptr, nullptr, &wait) <= 0) return reports;

  std::array<std::uint8_t, kReadBytes> buffer;
  if (connected() && FD_ISSET(tcp_, &readable)) {
    const auto n = ::recv(tcp_, buffer.data(), buffer.size(), 0);
    const ClientStep step = n > 0 ? core.received(std::span(buffer).first(
                                                      static_cast<std::size_t>(n)),
                                                  clock())
                                  : core.connection_lost();
    const auto more = carry_out(core, step);
    reports.insert(reports.end(), more.begin(), more.end());
  }
  if (FD_ISSET(udp_, &readable)) {
    sockaddr_in from{};
    socklen_t size = sizeof from;
    const auto n = ::recvfrom(udp_, buffer.data(), buffer.size(), 0,
                              reinterpret_cast<sockaddr*>(&from), &size);
    // Samples count only from the server's address.
    if (n > 0 && from.sin_addr.s_addr == server_.sin_addr.s_addr) {
      const auto more = carry_out(
          core, core.datagram(std::span(buffer).first(static_cast<std::size_t>(n)), clock()));
      reports.insert(reports.end(), more.begin(), more.end());
    }
  }
  return reports;
}

std::vector<ClientEvent> ClientSockets::carry_out(ClientCore& core, const ClientStep& step) {
  std::vector<ClientEvent> events = step.events;
  for (const ClientCommand& command : step.commands) {
    if (const auto* send = std::get_if<ClientSend>(&command)) {
      if (connected() && !detail::send_all(tcp_, send->bytes.data(), send->bytes.size())) {
        close_tcp();
        // The lost step's only command is a Disconnect, already done above.
        const ClientStep lost = core.connection_lost();
        events.insert(events.end(), lost.events.begin(), lost.events.end());
      }
    } else if (std::holds_alternative<Disconnect>(command)) {
      close_tcp();
    }
  }
  return events;
}

void ClientSockets::close_tcp() {
  if (tcp_ >= 0) ::close(tcp_);
  tcp_ = -1;
}

}  // namespace tfmini_net_sockets
