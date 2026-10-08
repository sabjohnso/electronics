#include <tfmini_net/server_core.hpp>

namespace tfmini_net {

using std::chrono::microseconds;
using Actions = std::vector<ServerAction>;

ServerCore::ServerCore(const ServerConfig& config)
    : config_(config),
      table_(config.capacity, config.heartbeat_timeout, config.first_session),
      heartbeat_(config.heartbeat_interval, microseconds{0}) {}

Actions ServerCore::connected(ConnectionId c, microseconds now) {
  forget(c);
  connections_.emplace(c, Connection{.decoder = {},
                                     .pending = PeerWatch(config_.heartbeat_timeout, now)});
  return {};
}

Actions ServerCore::received(ConnectionId c, std::span<const std::uint8_t> bytes,
                             microseconds now) {
  Actions out;
  auto it = connections_.find(c);
  if (it == connections_.end()) return out;
  it->second.decoder.feed(bytes);
  while (connections_.contains(c)) {
    auto message = connections_.at(c).decoder.next();
    if (!message) break;
    handle(c, *message, now, out);
  }
  if (connections_.contains(c) && connections_.at(c).decoder.failed()) close(c, out);
  return out;
}

void ServerCore::disconnected(ConnectionId c) { forget(c); }

Actions ServerCore::tick(microseconds now) {
  Actions out;
  std::vector<ConnectionId> silent;
  for (const auto& [c, connection] : connections_) {
    if (connection.pending && connection.pending->lost(now)) silent.push_back(c);
  }
  for (ConnectionId c : silent) close(c, out);

  for (ConnectionId c : table_.expire(now)) {
    out.push_back(SendControl{c, encode(Bye{})});
    close(c, out);
  }

  if (heartbeat_.due(now)) {
    to_all_clients(Heartbeat{}, out);
    heartbeat_.sent(now);
  }
  return out;
}

Actions ServerCore::measurement(const tfmini::Measurement& m, microseconds device_time,
                                microseconds utc) {
  Actions out;
  out.reserve(table_.clients().size());
  const std::uint32_t sequence = sequence_++;
  for (const Client& client : table_.clients()) {
    const Sample sample{.session = client.session,
                        .sequence = sequence,
                        .device_time_us = static_cast<std::uint64_t>(device_time.count()),
                        .utc_us = static_cast<std::uint64_t>(utc.count()),
                        .measurement = m};
    out.push_back(SendSample{client.connection, client.udp_port, encode(sample)});
  }
  return out;
}

Actions ServerCore::link_event(tfmini::LinkEvent event,
                               std::chrono::milliseconds link_timeout) {
  Actions out;
  to_all_clients(SensorStatus{.event = event, .link_timeout = link_timeout}, out);
  return out;
}

// A connection must open with Hello; a joined client may send only
// Heartbeat and Bye.  Anything else is a broken peer.
void ServerCore::handle(ConnectionId c, const ControlMessage& message, microseconds now,
                        Actions& out) {
  if (connections_.at(c).pending) {
    if (const auto* hello = std::get_if<Hello>(&message)) {
      welcome(c, *hello, now, out);
    } else {
      close(c, out);
    }
    return;
  }
  table_.heard(c, now);
  if (std::holds_alternative<Heartbeat>(message)) return;
  close(c, out);  // Bye, or a message a client must not send
}

void ServerCore::welcome(ConnectionId c, const Hello& hello, microseconds now,
                         Actions& out) {
  if (hello.version != kProtocolVersion) {
    out.push_back(SendControl{c, encode(Reject{RejectReason::unsupported_version})});
    close(c, out);
    return;
  }
  const auto session = table_.join(c, hello.udp_port, now);
  if (!session) {
    out.push_back(SendControl{c, encode(Reject{RejectReason::server_full})});
    close(c, out);
    return;
  }
  connections_.at(c).pending.reset();
  out.push_back(SendControl{c, encode(Welcome{.session = *session,
                                              .heartbeat_interval = config_.heartbeat_interval,
                                              .heartbeat_timeout = config_.heartbeat_timeout,
                                              .sensor = config_.sensor})});
}

void ServerCore::close(ConnectionId c, Actions& out) {
  forget(c);
  out.push_back(Close{c});
}

void ServerCore::forget(ConnectionId c) {
  connections_.erase(c);
  table_.leave(c);
}

void ServerCore::to_all_clients(const ControlMessage& message, Actions& out) const {
  const auto bytes = encode(message);
  for (const Client& client : table_.clients()) {
    out.push_back(SendControl{client.connection, bytes});
  }
}

}  // namespace tfmini_net
