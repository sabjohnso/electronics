#include <tfmini_net_sockets/server_sockets.hpp>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <span>

#include "socket_util.hpp"

namespace tfmini_net_sockets {

using namespace tfmini_net;

namespace {

constexpr int kBacklog = 4;
constexpr std::size_t kReadBytes = 256;

int open_listener(std::uint16_t port) {
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  const int yes = 1;
  ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = htonl(INADDR_ANY);
  if (::bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) != 0 ||
      ::listen(fd, kBacklog) != 0) {
    ::close(fd);
    return -1;
  }
  return fd;
}

}  // namespace

std::optional<ServerSockets> ServerSockets::open(std::uint16_t tcp_port) {
  const int listener = open_listener(tcp_port);
  if (listener < 0) return std::nullopt;
  const int udp = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (udp < 0) {
    ::close(listener);
    return std::nullopt;
  }
  return ServerSockets(listener, udp);
}

ServerSockets::ServerSockets(int listener, int udp) : listener_(listener), udp_(udp) {}

ServerSockets::ServerSockets(ServerSockets&& other) noexcept
    : listener_(other.listener_),
      udp_(other.udp_),
      peers_(std::move(other.peers_)),
      next_id_(other.next_id_) {
  other.listener_ = -1;
  other.udp_ = -1;
  other.peers_.clear();
}

ServerSockets::~ServerSockets() {
  for (const auto& [id, peer] : peers_) ::close(peer.fd);
  if (listener_ >= 0) ::close(listener_);
  if (udp_ >= 0) ::close(udp_);
}

std::uint16_t ServerSockets::port() const {
  sockaddr_in address{};
  socklen_t size = sizeof address;
  ::getsockname(listener_, reinterpret_cast<sockaddr*>(&address), &size);
  return ntohs(address.sin_port);
}

void ServerSockets::poll(ServerCore& core, std::chrono::milliseconds timeout,
                         const Clock& clock) {
  fd_set readable;
  FD_ZERO(&readable);
  FD_SET(listener_, &readable);
  int highest = listener_;
  for (const auto& [id, peer] : peers_) {
    FD_SET(peer.fd, &readable);
    highest = std::max(highest, peer.fd);
  }
  timeval wait = detail::to_timeval(timeout);
  if (::select(highest + 1, &readable, nullptr, nullptr, &wait) <= 0) return;

  std::vector<ConnectionId> ready;
  for (const auto& [id, peer] : peers_) {
    if (FD_ISSET(peer.fd, &readable)) ready.push_back(id);
  }
  for (ConnectionId id : ready) read_from(core, id, clock);
  if (FD_ISSET(listener_, &readable)) accept_one(core, clock);
}

void ServerSockets::carry_out(ServerCore& core, const std::vector<ServerAction>& actions) {
  for (const ServerAction& action : actions) {
    if (const auto* send = std::get_if<SendControl>(&action)) {
      const auto peer = peers_.find(send->to);
      if (peer == peers_.end()) continue;
      if (!detail::send_all(peer->second.fd, send->bytes.data(), send->bytes.size())) {
        drop(core, send->to);
      }
    } else if (const auto* sample = std::get_if<SendSample>(&action)) {
      const auto peer = peers_.find(sample->to);
      if (peer == peers_.end()) continue;
      sockaddr_in target = peer->second.address;
      target.sin_port = htons(sample->udp_port);
      ::sendto(udp_, sample->datagram.data(), sample->datagram.size(), MSG_DONTWAIT,
               reinterpret_cast<sockaddr*>(&target), sizeof target);
    } else if (const auto* close = std::get_if<Close>(&action)) {
      const auto peer = peers_.find(close->connection);
      if (peer == peers_.end()) continue;
      ::close(peer->second.fd);
      peers_.erase(peer);
    }
  }
}

void ServerSockets::accept_one(ServerCore& core, const Clock& clock) {
  sockaddr_in address{};
  socklen_t size = sizeof address;
  const int fd = ::accept(listener_, reinterpret_cast<sockaddr*>(&address), &size);
  if (fd < 0) return;
  const ConnectionId id = next_id_++;
  peers_.emplace(id, Peer{.fd = fd, .address = address});
  carry_out(core, core.connected(id, clock()));
}

void ServerSockets::read_from(ServerCore& core, ConnectionId id, const Clock& clock) {
  std::array<std::uint8_t, kReadBytes> buffer;
  const auto n = ::recv(peers_.at(id).fd, buffer.data(), buffer.size(), 0);
  if (n <= 0) {
    drop(core, id);
    return;
  }
  carry_out(core, core.received(id, std::span(buffer).first(static_cast<std::size_t>(n)),
                                clock()));
}

void ServerSockets::drop(ServerCore& core, ConnectionId id) {
  const auto peer = peers_.find(id);
  if (peer == peers_.end()) return;
  ::close(peer->second.fd);
  peers_.erase(peer);
  core.disconnected(id);
}

}  // namespace tfmini_net_sockets
