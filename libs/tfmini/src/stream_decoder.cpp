#include <tfmini/stream_decoder.hpp>

#include <algorithm>

namespace tfmini {

std::vector<Measurement> StreamDecoder::feed(
    std::span<const std::uint8_t> bytes) {
  std::vector<Measurement> measurements;
  for (const std::uint8_t byte : bytes) {
    if (const auto m = push(byte)) {
      measurements.push_back(*m);
    }
  }
  return measurements;
}

// Invariant between calls: the window holds fewer than kFrameSize bytes and
// could start a frame.
std::optional<Measurement> StreamDecoder::push(std::uint8_t byte) {
  window_[size_++] = byte;
  resynchronize();
  if (size_ < kFrameSize) {
    return std::nullopt;
  }
  if (const auto m = decode(window_)) {
    size_ = 0;
    return m;
  }
  // A full window that fails to decode is not a frame. A real frame may
  // still begin at a later byte, so slide by one rather than discard all.
  drop_front();
  resynchronize();
  return std::nullopt;
}

void StreamDecoder::resynchronize() {
  while (size_ > 0 && !could_start_frame(std::span(window_).first(size_))) {
    drop_front();
  }
}

// Precondition: size_ > 0.
void StreamDecoder::drop_front() {
  std::copy(window_.begin() + 1, window_.begin() + size_, window_.begin());
  --size_;
}

}  // namespace tfmini
