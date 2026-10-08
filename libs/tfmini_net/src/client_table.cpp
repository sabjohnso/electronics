#include <tfmini_net/client_table.hpp>

#include <algorithm>

namespace tfmini_net {

using std::chrono::microseconds;

ClientTable::ClientTable(std::size_t capacity, microseconds timeout,
                         std::uint32_t first_session)
    : capacity_(capacity), timeout_(timeout), next_session_(first_session) {}

std::optional<std::uint32_t> ClientTable::join(ConnectionId connection,
                                               std::uint16_t udp_port,
                                               microseconds now) {
  if (clients_.size() >= capacity_) return std::nullopt;
  const std::uint32_t session = next_session_++;
  clients_.push_back({.connection = connection,
                      .session = session,
                      .udp_port = udp_port,
                      .watch = PeerWatch(timeout_, now)});
  return session;
}

void ClientTable::heard(ConnectionId connection, microseconds now) {
  for (Client& c : clients_) {
    if (c.connection == connection) c.watch.heard(now);
  }
}

void ClientTable::leave(ConnectionId connection) {
  std::erase_if(clients_,
                [&](const Client& c) { return c.connection == connection; });
}

std::vector<ConnectionId> ClientTable::expire(microseconds now) {
  std::vector<ConnectionId> expired;
  for (const Client& c : clients_) {
    if (c.watch.lost(now)) expired.push_back(c.connection);
  }
  std::erase_if(clients_, [&](const Client& c) { return c.watch.lost(now); });
  return expired;
}

}  // namespace tfmini_net
