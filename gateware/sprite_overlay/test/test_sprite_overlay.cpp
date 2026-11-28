#include "Vsprite_overlay_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

namespace {

// The values in sprite_overlay_tb.v.
constexpr unsigned size = 4;
constexpr std::uint16_t sprite_colour = 0x1234;

std::uint16_t colour_at(unsigned x, unsigned y, unsigned sprite_x,
                        unsigned sprite_y, std::uint16_t background) {
  VerilatedContext context;
  Vsprite_overlay_tb overlay{&context};
  overlay.x = static_cast<std::uint16_t>(x);
  overlay.y = static_cast<std::uint16_t>(y);
  overlay.sprite_x = static_cast<std::uint16_t>(sprite_x);
  overlay.sprite_y = static_cast<std::uint16_t>(sprite_y);
  overlay.background = background;
  overlay.eval();
  return overlay.colour;
}

bool inside(unsigned value, unsigned start) {
  return start <= value && value < start + size;
}

}  // namespace

TEST_CASE("inside the square the colour is the sprite colour, else the background") {
  rc::prop("colour(x, y) == in square ? sprite : background",
           [](std::uint8_t x, std::uint8_t y, std::uint8_t sprite_x,
              std::uint8_t sprite_y, std::uint16_t background) {
             const bool in_square = inside(x, sprite_x) && inside(y, sprite_y);
             RC_ASSERT(colour_at(x, y, sprite_x, sprite_y, background) ==
                       (in_square ? sprite_colour : background));
           });
}

TEST_CASE("the square covers exactly size x size pixels") {
  REQUIRE(colour_at(10, 20, 10, 20, 0) == sprite_colour);
  REQUIRE(colour_at(13, 23, 10, 20, 0) == sprite_colour);
  REQUIRE(colour_at(14, 23, 10, 20, 0) == 0);
  REQUIRE(colour_at(13, 24, 10, 20, 0) == 0);
  REQUIRE(colour_at(9, 20, 10, 20, 0) == 0);
}
