#pragma once

// The bytes of the outputs of the book, as the gateware sends them:
//
// - a top of book: 'T', then the bid price, the bid size, the ask price and
//   the ask size, each 4 bytes big-endian (17 bytes);
// - an error: 'R', then the error code (1 byte) and the reference (8 bytes,
//   big-endian), 10 bytes.

#include <book/book.hpp>

#include <cstdint>
#include <span>
#include <vector>

namespace book {

std::vector<std::uint8_t> encode(const Output& output);

// Finds the outputs in a stream of bytes that comes in chunks of any size.
class OutputDecoder {
 public:
  // The outputs that end in <bytes>, in order.  A byte that starts no
  // output is skipped.
  std::vector<Output> feed(std::span<const std::uint8_t> bytes);

 private:
  std::vector<std::uint8_t> pending_;
};

}  // namespace book
