#pragma once

// TFMini-S UART measurement frames.
//
// Wire format (9 bytes, little-endian fields):
//   0x59 0x59 Dist_L Dist_H Strength_L Strength_H Temp_L Temp_H Checksum

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace tfmini {

// One reading, exactly as the sensor reports it.
struct Measurement {
  std::uint16_t distance;         // centimetres in the default output format
  std::uint16_t strength;         // signal amplitude
  std::uint16_t temperature_raw;  // chip temperature, sensor encoding

  friend bool operator==(const Measurement&, const Measurement&) = default;
};

inline constexpr std::size_t kFrameSize = 9;
using Frame = std::array<std::uint8_t, kFrameSize>;

Frame encode(const Measurement& m);

// The measurement in `frame`, or nothing if the header or checksum is wrong.
std::optional<Measurement> decode(const Frame& frame);

// Whether `bytes` (at most kFrameSize of them) could be the first bytes of a
// frame, judged by the header alone.
bool could_start_frame(std::span<const std::uint8_t> bytes);

// The low byte of the sum of `bytes`; the protocol's checksum for both
// measurement frames and command frames.
std::uint8_t checksum(std::span<const std::uint8_t> bytes);

}  // namespace tfmini
