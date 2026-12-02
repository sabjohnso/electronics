#include "generators.hpp"

#include <book/book.hpp>
#include <book/output.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

TEST_CASE("the decoder gives back the outputs for each split of the bytes") {
  rc::prop("decode(chunks(encode(os))) == os", [] {
    const auto outputs =
        *rc::gen::container<std::vector<book::Output>>(book::test::output());
    std::vector<std::uint8_t> stream;
    for (const book::Output& output : outputs) {
      const std::vector<std::uint8_t> bytes = book::encode(output);
      stream.insert(stream.end(), bytes.begin(), bytes.end());
    }
    book::OutputDecoder decoder;
    std::vector<book::Output> received;
    std::size_t offset = 0;
    while (offset < stream.size()) {
      const auto chunk = *rc::gen::inRange<std::size_t>(1, 30);
      const std::size_t end = std::min(stream.size(), offset + chunk);
      for (const book::Output& output :
           decoder.feed(std::span{stream}.subspan(offset, end - offset))) {
        received.push_back(output);
      }
      offset = end;
    }
    RC_ASSERT(received == outputs);
  });
}

TEST_CASE("a top of book is T and four 4-byte numbers, big-endian") {
  const std::vector<std::uint8_t> bytes =
      book::encode(book::TopOfBook{0x01020304, 5, 0x0a0b0c0d, 6});
  REQUIRE(bytes == std::vector<std::uint8_t>{'T', 1, 2, 3, 4, 0, 0, 0, 5,
                                             10, 11, 12, 13, 0, 0, 0, 6});
}

TEST_CASE("an error is R, the code and the 8-byte reference") {
  const std::vector<std::uint8_t> bytes =
      book::encode(book::Error{book::ErrorCode::unknown_order, 0x0102});
  REQUIRE(bytes == std::vector<std::uint8_t>{'R', 3, 0, 0, 0, 0, 0, 0, 1, 2});
}
