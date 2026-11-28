#include "Vcolour_bars.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <array>
#include <cstdint>

namespace {

// The default width of colour_bars.v.
constexpr unsigned width = 240;
constexpr unsigned bar_width = width / 8;

// The bars from the left, in RGB 5-6-5.
constexpr std::array<std::uint16_t, 8> bars{
    0xffff,  // white
    0xffe0,  // yellow
    0x07ff,  // cyan
    0x07e0,  // green
    0xf81f,  // magenta
    0xf800,  // red
    0x001f,  // blue
    0x0000,  // black
};

std::uint16_t colour_at(unsigned x);

}  // namespace

TEST_CASE("the display shows eight bars of equal width") {
  rc::prop("colour(x) is the colour of bar x / (width / 8)",
           [](std::uint16_t raw_x) {
             const unsigned x = raw_x % width;
             RC_ASSERT(colour_at(x) == bars.at(x / bar_width));
           });
}

TEST_CASE("the bars start with white at the left and end with black") {
  REQUIRE(colour_at(0) == 0xffff);
  REQUIRE(colour_at(width - 1) == 0x0000);
}

namespace {

std::uint16_t colour_at(unsigned x) {
  VerilatedContext context;
  Vcolour_bars pattern{&context};
  pattern.x = static_cast<std::uint16_t>(x);
  pattern.eval();
  return pattern.colour;
}

}  // namespace
