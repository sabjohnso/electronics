#pragma once

// Turns the sensor's continuous UART byte stream into measurements.

#include <tfmini/frame.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace tfmini {

// Accepts bytes in chunks of any size. After noise, a dropped byte, or a
// corrupted frame, it finds the start of the next frame by itself. Its
// memory use is fixed at one frame.
class StreamDecoder {
 public:
  // The measurements completed by `bytes`, in arrival order.
  std::vector<Measurement> feed(std::span<const std::uint8_t> bytes);

 private:
  std::optional<Measurement> push(std::uint8_t byte);
  void resynchronize();
  void drop_front();

  Frame window_{};  // a contiguous run of the most recent input bytes
  std::size_t size_ = 0;
};

}  // namespace tfmini
