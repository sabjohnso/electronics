#include "Vwireworld_view.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

namespace {

// The default parameters of wireworld_view.
constexpr unsigned cell = 4;
constexpr unsigned columns = 60;

// RGB 5-6-5 colours.
constexpr std::uint16_t black = 0x0000;
constexpr std::uint16_t blue = 0x001f;
constexpr std::uint16_t red = 0xf800;
constexpr std::uint16_t yellow = 0xffe0;

class View {
 public:
  unsigned cell_addr(unsigned x, unsigned y) {
    view_.x = static_cast<std::uint16_t>(x);
    view_.y = static_cast<std::uint16_t>(y);
    view_.eval();
    return view_.cell_addr;
  }

  std::uint16_t colour(std::uint8_t code) {
    view_.cell_data = code;
    view_.eval();
    return view_.colour;
  }

 private:
  VerilatedContext context_;
  Vwireworld_view view_{&context_};
};

}  // namespace

TEST_CASE("each pixel reads the cell that holds it") {
  rc::prop("addr(x, y) == (y / CELL) * COLUMNS + x / CELL", [] {
    const auto x = *rc::gen::inRange(0U, 240U);
    const auto y = *rc::gen::inRange(0U, 320U);
    View view;
    RC_ASSERT(view.cell_addr(x, y) == (y / cell) * columns + x / cell);
  });
}

TEST_CASE("each state of a cell has its colour") {
  View view;
  REQUIRE(view.colour(0) == black);   // empty
  REQUIRE(view.colour(1) == blue);    // electron head
  REQUIRE(view.colour(2) == red);     // electron tail
  REQUIRE(view.colour(3) == yellow);  // conductor
}
