#include "Vscroller_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

namespace {

// The values in scroller_tb.v.
constexpr unsigned width = 240;
constexpr unsigned step = 7;

// The clock cycles between two advances, and whether <advance> is high
// after them.
struct Gap {
  std::uint8_t idle_cycles;
  bool advance;
};

class Scroller {
 public:
  Scroller() : scroller_{&context_} {
    scroller_.clk = 0;
    scroller_.advance = 0;
    scroller_.eval();
  }

  // Gives one rising clock edge with <advance> at the given level.
  void tick(bool advance) {
    scroller_.advance = advance;
    scroller_.clk = 1;
    scroller_.eval();
    scroller_.clk = 0;
    scroller_.eval();
  }

  unsigned column(unsigned x) {
    scroller_.x = static_cast<std::uint16_t>(x);
    scroller_.eval();
    return scroller_.column;
  }

 private:
  VerilatedContext context_;
  Vscroller_tb scroller_;
};

}  // namespace

namespace rc {

template <>
struct Arbitrary<Gap> {
  static Gen<Gap> arbitrary() {
    return gen::build<Gap>(
        gen::set(&Gap::idle_cycles, gen::inRange<std::uint8_t>(0, 5)),
        gen::set(&Gap::advance));
  }
};

}  // namespace rc

TEST_CASE("before the first advance, each column is its own x") {
  Scroller scroller;
  for (unsigned x = 0; x < width; ++x) {
    REQUIRE(scroller.column(x) == x);
  }
}

TEST_CASE("after n advances, column(x) is (x + n * step) mod width") {
  rc::prop("only the advances move the pattern",
           [](const std::vector<Gap>& gaps, std::uint16_t raw_x) {
             const unsigned x = raw_x % width;
             Scroller scroller;
             unsigned advances = 0;
             for (const Gap& gap : gaps) {
               for (unsigned cycle = 0; cycle < gap.idle_cycles; ++cycle) {
                 scroller.tick(false);
               }
               scroller.tick(gap.advance);
               advances += gap.advance ? 1 : 0;
             }
             RC_ASSERT(scroller.column(x) == (x + advances * step) % width);
           });
}
