// The stream with the default geometry of ili9341.v, which the projects
// use.
#include "Vili9341_display_tb.h"
#include "ili9341_stream.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace ili9341_test;

namespace {

// The values in ili9341_display_tb.v.
constexpr unsigned width = 240;
constexpr unsigned height = 320;
constexpr unsigned wait_cycles = 50;

const std::vector<Word>& display_words() {
  static const std::vector<Word> words =
      words_of(stream<Vili9341_display_tb>({true}, 10 * wait_cycles));
  return words;
}

}  // namespace

TEST_CASE("a 240 x 320 display gets the address window of the full display") {
  const std::vector<Word>& words = display_words();
  const std::vector<Word> setup = setup_words(width, height);
  REQUIRE(words.size() >= setup.size());
  const auto setup_size = static_cast<std::ptrdiff_t>(setup.size());

  REQUIRE(std::vector<Word>(words.begin(), words.begin() + setup_size) ==
          setup);
}

TEST_CASE("a 240 x 320 display gets 76 800 pixels") {
  REQUIRE(display_words().size() ==
          setup_words(width, height).size() + 2 * width * height);
}

TEST_CASE("pixel k of the 240 x 320 display has the colour of its position") {
  const std::size_t pixel_start = setup_words(width, height).size();
  rc::prop("the colour of pixel k is k mod 65536",
           [pixel_start](std::uint32_t raw_index) {
             const std::size_t k = raw_index % (width * height);
             const auto colour = static_cast<std::uint16_t>(k);
             const std::size_t at = pixel_start + 2 * k;
             RC_ASSERT(display_words().at(at) ==
                       data(static_cast<std::uint8_t>(colour >> 8)));
             RC_ASSERT(display_words().at(at + 1) ==
                       data(static_cast<std::uint8_t>(colour)));
           });
}
