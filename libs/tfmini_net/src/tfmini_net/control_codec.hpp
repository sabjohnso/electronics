#pragma once

// Control messages on the wire.  Each message is a 16-bit little-endian
// length, then a type byte, then the payload; the length counts the type
// byte and the payload.

#include <tfmini_net/messages.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <vector>

namespace tfmini_net {

// The largest length a message may declare.  Every message is smaller; a
// larger length fails the stream at once, so a peer cannot make the
// decoder buffer more than this.
inline constexpr std::size_t kMaxMessageBytes = 32;

std::vector<std::uint8_t> encode(const ControlMessage& message);

// Splits a TCP byte stream back into messages.  A malformed message fails
// the stream for good: the peer is broken, so the connection should close.
class ControlDecoder {
 public:
  void feed(std::span<const std::uint8_t> bytes);

  // The next complete message, if one has arrived.
  std::optional<ControlMessage> next();

  bool failed() const { return failed_; }

 private:
  std::deque<std::uint8_t> pending_;
  bool failed_ = false;
};

}  // namespace tfmini_net
