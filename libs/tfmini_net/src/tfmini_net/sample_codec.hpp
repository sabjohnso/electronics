#pragma once

// Samples on the wire: one UDP datagram per sample, little-endian, starting
// with the magic bytes "TFNS" and the protocol version.

#include <tfmini_net/messages.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace tfmini_net {

inline constexpr std::size_t kSampleBytes = 35;

using SampleDatagram = std::array<std::uint8_t, kSampleBytes>;

SampleDatagram encode(const Sample& sample);

// Nothing when the datagram is not a sample of this protocol version.
std::optional<Sample> decode_sample(std::span<const std::uint8_t> datagram);

}  // namespace tfmini_net
