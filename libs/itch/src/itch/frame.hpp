#pragma once

// The frames of the stream to the order book: each message has a 2-byte
// big-endian length in front of it, as in the NASDAQ binary files and in
// SoupBinTCP.

#include <itch/message.hpp>

#include <cstdint>
#include <span>
#include <vector>

namespace itch {

// The length of <message> and its bytes.
std::vector<std::uint8_t> frame(const Message& message);

// Finds the messages in a stream of bytes that comes in chunks of any size.
class Deframer {
 public:
  // The payloads (the bytes of each message, without the length) that end
  // in <bytes>, in order.  The bytes of an incomplete frame wait for the
  // next chunk.
  std::vector<std::vector<std::uint8_t>> feed(
      std::span<const std::uint8_t> bytes);

 private:
  std::vector<std::uint8_t> pending_;
};

}  // namespace itch
