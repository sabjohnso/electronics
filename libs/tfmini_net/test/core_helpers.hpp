#pragma once

// Helpers for reading the actions of the server and client cores in tests.

#include <tfmini_net/control_codec.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace tfmini_net_test {

// The single control message in `bytes`, or nothing.
inline std::optional<tfmini_net::ControlMessage> only_message(
    std::span<const std::uint8_t> bytes) {
  tfmini_net::ControlDecoder decoder;
  decoder.feed(bytes);
  auto first = decoder.next();
  if (!first || decoder.next() || decoder.failed()) return std::nullopt;
  return first;
}

template <typename T>
bool is(const std::optional<tfmini_net::ControlMessage>& m) {
  return m && std::holds_alternative<T>(*m);
}

}  // namespace tfmini_net_test
