#include <tfmini/frame.hpp>

#include <algorithm>
#include <numeric>

namespace tfmini {

namespace {

constexpr std::uint8_t kHeader = 0x59;
constexpr std::size_t kChecksumIndex = kFrameSize - 1;

std::uint8_t low_byte(std::uint16_t v) { return v & 0xFF; }
std::uint8_t high_byte(std::uint16_t v) { return v >> 8; }

std::uint16_t little_endian(std::uint8_t low, std::uint8_t high) {
  return static_cast<std::uint16_t>(low | (high << 8));
}

std::span<const std::uint8_t> covered_by_checksum(const Frame& frame) {
  return std::span(frame).first(kChecksumIndex);
}

bool well_formed(const Frame& frame) {
  return frame[0] == kHeader && frame[1] == kHeader &&
         frame[kChecksumIndex] == checksum(covered_by_checksum(frame));
}

}  // namespace

Frame encode(const Measurement& m) {
  Frame frame{kHeader,
              kHeader,
              low_byte(m.distance),
              high_byte(m.distance),
              low_byte(m.strength),
              high_byte(m.strength),
              low_byte(m.temperature_raw),
              high_byte(m.temperature_raw),
              0};
  frame[kChecksumIndex] = checksum(covered_by_checksum(frame));
  return frame;
}

std::optional<Measurement> decode(const Frame& frame) {
  if (!well_formed(frame)) {
    return std::nullopt;
  }
  return Measurement{.distance = little_endian(frame[2], frame[3]),
                     .strength = little_endian(frame[4], frame[5]),
                     .temperature_raw = little_endian(frame[6], frame[7])};
}

bool could_start_frame(std::span<const std::uint8_t> bytes) {
  const std::size_t header_bytes = std::min<std::size_t>(bytes.size(), 2);
  return std::all_of(bytes.begin(), bytes.begin() + header_bytes,
                     [](std::uint8_t b) { return b == kHeader; });
}

std::uint8_t checksum(std::span<const std::uint8_t> bytes) {
  // Unsigned wraparound of std::uint8_t performs the modulo-256 reduction.
  return std::accumulate(bytes.begin(), bytes.end(), std::uint8_t{0},
                         [](std::uint8_t sum, std::uint8_t b) {
                           return static_cast<std::uint8_t>(sum + b);
                         });
}

}  // namespace tfmini
