#include <tfmini_net/control_codec.hpp>

#include <cstddef>
#include <type_traits>

#include "wire.hpp"

namespace tfmini_net {

namespace {

// Type bytes on the wire.
enum Type : std::uint8_t {
  kHello = 1,
  kWelcome = 2,
  kReject = 3,
  kHeartbeat = 4,
  kSensorStatus = 5,
  kBye = 6,
};

constexpr std::size_t kLengthBytes = 2;

using Ms = std::chrono::milliseconds;

std::uint8_t reason_byte(RejectReason r) {
  return r == RejectReason::server_full ? 1 : 2;
}

std::optional<RejectReason> reason_from(std::uint8_t b) {
  switch (b) {
    case 1: return RejectReason::server_full;
    case 2: return RejectReason::unsupported_version;
    default: return std::nullopt;
  }
}

std::uint8_t event_byte(tfmini::LinkEvent e) {
  switch (e) {
    case tfmini::LinkEvent::silent: return 1;
    case tfmini::LinkEvent::garbled: return 2;
    case tfmini::LinkEvent::recovered: return 3;
  }
  return 0;
}

std::optional<tfmini::LinkEvent> event_from(std::uint8_t b) {
  switch (b) {
    case 1: return tfmini::LinkEvent::silent;
    case 2: return tfmini::LinkEvent::garbled;
    case 3: return tfmini::LinkEvent::recovered;
    default: return std::nullopt;
  }
}

// Writes the type byte and payload of each message.
struct Body {
  wire::Writer& w;

  void operator()(const Hello& m) {
    w.put<std::uint8_t>(kHello);
    w.put(m.version);
    w.put(m.udp_port);
  }
  void operator()(const Welcome& m) {
    w.put<std::uint8_t>(kWelcome);
    w.put(m.session);
    w.put(static_cast<std::uint32_t>(m.heartbeat_interval.count()));
    w.put(static_cast<std::uint32_t>(m.heartbeat_timeout.count()));
    w.put(m.sensor.major);
    w.put(m.sensor.minor);
    w.put(m.sensor.patch);
  }
  void operator()(const Reject& m) {
    w.put<std::uint8_t>(kReject);
    w.put(reason_byte(m.reason));
  }
  void operator()(const Heartbeat&) { w.put<std::uint8_t>(kHeartbeat); }
  void operator()(const SensorStatus& m) {
    w.put<std::uint8_t>(kSensorStatus);
    w.put(event_byte(m.event));
    w.put(static_cast<std::uint32_t>(m.link_timeout.count()));
  }
  void operator()(const Bye&) { w.put<std::uint8_t>(kBye); }
};

// Parses the payload of a message of type `type`; nothing if it is
// malformed.
std::optional<ControlMessage> parse(std::uint8_t type, wire::Reader& r) {
  switch (type) {
    case kHello: {
      Hello m{.version = r.get<std::uint8_t>(), .udp_port = r.get<std::uint16_t>()};
      return m;
    }
    case kWelcome: {
      Welcome m{};
      m.session = r.get<std::uint32_t>();
      m.heartbeat_interval = Ms{r.get<std::uint32_t>()};
      m.heartbeat_timeout = Ms{r.get<std::uint32_t>()};
      m.sensor.major = r.get<std::uint8_t>();
      m.sensor.minor = r.get<std::uint8_t>();
      m.sensor.patch = r.get<std::uint8_t>();
      return m;
    }
    case kReject: {
      const auto reason = reason_from(r.get<std::uint8_t>());
      if (!reason) return std::nullopt;
      return Reject{*reason};
    }
    case kHeartbeat:
      return Heartbeat{};
    case kSensorStatus: {
      const auto event = event_from(r.get<std::uint8_t>());
      const Ms timeout{r.get<std::uint32_t>()};
      if (!event) return std::nullopt;
      return SensorStatus{.event = *event, .link_timeout = timeout};
    }
    case kBye:
      return Bye{};
    default:
      return std::nullopt;
  }
}

}  // namespace

std::vector<std::uint8_t> encode(const ControlMessage& message) {
  std::vector<std::uint8_t> body;
  wire::Writer body_writer(body);
  std::visit(Body{body_writer}, message);

  std::vector<std::uint8_t> out;
  wire::Writer w(out);
  w.put(static_cast<std::uint16_t>(body.size()));
  out.insert(out.end(), body.begin(), body.end());
  return out;
}

void ControlDecoder::feed(std::span<const std::uint8_t> bytes) {
  if (!failed_) pending_.insert(pending_.end(), bytes.begin(), bytes.end());
}

std::optional<ControlMessage> ControlDecoder::next() {
  if (failed_ || pending_.size() < kLengthBytes) return std::nullopt;
  const std::size_t length = pending_[0] | (std::size_t{pending_[1]} << 8);
  if (length == 0 || length > kMaxMessageBytes) {
    failed_ = true;
    return std::nullopt;
  }
  if (pending_.size() < kLengthBytes + length) return std::nullopt;

  const std::vector<std::uint8_t> body(pending_.begin() + kLengthBytes,
                                       pending_.begin() + kLengthBytes + length);
  pending_.erase(pending_.begin(), pending_.begin() + kLengthBytes + length);

  wire::Reader r{std::span<const std::uint8_t>(body).subspan(1)};
  auto message = parse(body[0], r);
  if (!message || !r.ok() || !r.at_end()) {
    failed_ = true;
    pending_.clear();
    return std::nullopt;
  }
  return message;
}

}  // namespace tfmini_net
