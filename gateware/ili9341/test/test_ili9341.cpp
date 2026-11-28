#include "Vili9341_tb.h"
#include "ili9341_stream.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace ili9341_test;

namespace {

// The values in ili9341_tb.v.
constexpr unsigned width = 300;
constexpr unsigned height = 2;
constexpr unsigned wait_cycles = 50;

std::vector<Transfer> stream(const std::vector<bool>& ready_pattern) {
  return ili9341_test::stream<Vili9341_tb>(ready_pattern, 10 * wait_cycles);
}

std::vector<Word> setup_words() {
  return ili9341_test::setup_words(width, height);
}
std::size_t pixel_start() { return setup_words().size(); }

const std::vector<bool> always_ready{true};

}  // namespace

TEST_CASE("the stream sets up the display, then fills its memory") {
  const std::vector<Word> words = words_of(stream(always_ready));
  REQUIRE(words.size() >= setup_words().size());
  const auto setup_size = static_cast<std::ptrdiff_t>(setup_words().size());
  const std::vector<Word> setup(words.begin(), words.begin() + setup_size);

  REQUIRE(setup == setup_words());
}

TEST_CASE("the stream holds two data bytes for each pixel, and nothing more") {
  const std::vector<Word> words = words_of(stream(always_ready));

  REQUIRE(words.size() == pixel_start() + 2 * width * height);
}

TEST_CASE("pixel k of the stream has the colour of (k mod width, k / width)") {
  const std::vector<Word> words = words_of(stream(always_ready));
  rc::prop("the high byte comes first", [&words](std::uint16_t raw_index) {
    const std::size_t k = raw_index % (width * height);
    const auto colour = static_cast<std::uint16_t>(k);
    const std::size_t at = pixel_start() + 2 * k;
    RC_ASSERT(words.at(at) == data(static_cast<std::uint8_t>(colour >> 8)));
    RC_ASSERT(words.at(at + 1) == data(static_cast<std::uint8_t>(colour)));
  });
}

TEST_CASE("the display gets a wait at power on, after reset and after sleep out") {
  const std::vector<Transfer> transfers = stream(always_ready);

  // Transfer 0 is the reset, 1 is the sleep out and 2 is the next command.
  REQUIRE(transfers.at(0).cycle >= wait_cycles);
  REQUIRE(transfers.at(1).cycle - transfers.at(0).cycle >= wait_cycles);
  REQUIRE(transfers.at(2).cycle - transfers.at(1).cycle >= wait_cycles);
}

TEST_CASE("the stream does not depend on when the sink is ready") {
  const std::vector<Word> expected = words_of(stream(always_ready));
  rc::prop("stream(any pattern) == stream(always ready)",
           [&expected](std::vector<bool> pattern) {
             pattern.push_back(true);
             RC_ASSERT(words_of(stream(pattern)) == expected);
           });
}
