#pragma once

// Little-endian writing and reading of fixed-width integers.  Private to
// tfmini_net.

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace tfmini_net::wire {

class Writer {
 public:
  explicit Writer(std::vector<std::uint8_t>& out) : out_(out) {}

  template <typename T>
  void put(T value) {
    for (std::size_t i = 0; i < sizeof(T); ++i) {
      out_.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
    }
  }

 private:
  std::vector<std::uint8_t>& out_;
};

// Writes into a fixed buffer from its start; the caller sizes the buffer
// for everything it writes.
class SpanWriter {
 public:
  explicit SpanWriter(std::span<std::uint8_t> out) : out_(out) {}

  template <typename T>
  void put(T value) {
    for (std::size_t i = 0; i < sizeof(T); ++i) {
      out_[at_++] = static_cast<std::uint8_t>(value >> (8 * i));
    }
  }

 private:
  std::span<std::uint8_t> out_;
  std::size_t at_ = 0;
};

// Reads from the front of `bytes`; once a read runs past the end, every
// later read returns 0 and ok() is false.
class Reader {
 public:
  explicit Reader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

  template <typename T>
  T get() {
    if (bytes_.size() < sizeof(T)) {
      ok_ = false;
      bytes_ = {};
      return 0;
    }
    T value = 0;
    for (std::size_t i = 0; i < sizeof(T); ++i) {
      value |= static_cast<T>(static_cast<T>(bytes_[i]) << (8 * i));
    }
    bytes_ = bytes_.subspan(sizeof(T));
    return value;
  }

  bool ok() const { return ok_; }
  bool at_end() const { return bytes_.empty(); }

 private:
  std::span<const std::uint8_t> bytes_;
  bool ok_ = true;
};

}  // namespace tfmini_net::wire
