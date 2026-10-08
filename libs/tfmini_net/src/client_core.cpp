#include <tfmini_net/client_core.hpp>

#include <tfmini_net/sample_codec.hpp>

namespace tfmini_net {

using std::chrono::microseconds;

namespace {

// True when `sequence` is less than 2^31 ahead of `last`.
bool newer(std::uint32_t sequence, std::uint32_t last) {
  return static_cast<std::int32_t>(sequence - last) > 0;
}

}  // namespace

ClientCore::ClientCore(const ClientConfig& config, microseconds now)
    : config_(config), server_(config.welcome_timeout, now) {}

ClientStep ClientCore::start(microseconds now) {
  server_ = PeerWatch(config_.welcome_timeout, now);
  return {.commands = {ClientSend{encode(Hello{.version = kProtocolVersion,
                                               .udp_port = config_.udp_port})}},
          .events = {}};
}

ClientStep ClientCore::received(std::span<const std::uint8_t> bytes, microseconds now) {
  ClientStep out;
  if (state_ == State::disconnected) return out;
  decoder_.feed(bytes);
  while (state_ != State::disconnected) {
    const auto message = decoder_.next();
    if (!message) break;
    handle(*message, now, out);
  }
  if (state_ != State::disconnected && decoder_.failed()) end(ProtocolError{}, out);
  return out;
}

ClientStep ClientCore::datagram(std::span<const std::uint8_t> bytes, microseconds) {
  ClientStep out;
  if (state_ != State::joined) return out;
  const auto sample = decode_sample(bytes);
  if (!sample || sample->session != session_) return out;
  if (last_sequence_ && !newer(sample->sequence, *last_sequence_)) return out;
  const std::uint32_t missed = last_sequence_ ? sample->sequence - *last_sequence_ - 1 : 0;
  last_sequence_ = sample->sequence;
  out.events.push_back(SampleArrived{*sample, missed});
  return out;
}

ClientStep ClientCore::tick(microseconds now) {
  ClientStep out;
  if (state_ == State::disconnected) return out;
  if (server_.lost(now)) {
    end(ServerLost{}, out);
  } else if (heartbeat_ && heartbeat_->due(now)) {
    out.commands.push_back(ClientSend{encode(Heartbeat{})});
    heartbeat_->sent(now);
  }
  return out;
}

ClientStep ClientCore::connection_lost() {
  ClientStep out;
  if (state_ != State::disconnected) end(ServerLost{}, out);
  return out;
}

ClientStep ClientCore::stop() {
  ClientStep out;
  if (state_ == State::disconnected) return out;
  out.commands.push_back(ClientSend{encode(Bye{})});
  state_ = State::disconnected;
  out.commands.push_back(Disconnect{});
  return out;
}

// Before Welcome the server may only answer Welcome or Reject; after it,
// only Heartbeat, SensorStatus and Bye.
void ClientCore::handle(const ControlMessage& message, microseconds now, ClientStep& out) {
  server_.heard(now);
  if (state_ == State::waiting) {
    if (const auto* welcome = std::get_if<Welcome>(&message)) {
      state_ = State::joined;
      session_ = welcome->session;
      server_ = PeerWatch(welcome->heartbeat_timeout, now);
      heartbeat_.emplace(welcome->heartbeat_interval, now);
      out.events.push_back(Joined{*welcome});
    } else if (const auto* reject = std::get_if<Reject>(&message)) {
      end(Rejected{reject->reason}, out);
    } else {
      end(ProtocolError{}, out);
    }
    return;
  }
  if (std::holds_alternative<Heartbeat>(message)) return;
  if (const auto* status = std::get_if<SensorStatus>(&message)) {
    out.events.push_back(StatusReport{status->event, status->link_timeout});
  } else if (std::holds_alternative<Bye>(message)) {
    end(ServerLeft{}, out);
  } else {
    end(ProtocolError{}, out);
  }
}

void ClientCore::end(ClientEvent why, ClientStep& out) {
  out.events.push_back(std::move(why));
  state_ = State::disconnected;
  out.commands.push_back(Disconnect{});
}

}  // namespace tfmini_net
