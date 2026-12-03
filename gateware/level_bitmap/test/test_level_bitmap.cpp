#include "Vlevel_bitmap_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <array>
#include <cstdint>
#include <optional>
#include <ostream>
#include <set>
#include <vector>

namespace {

// The size of level_bitmap_tb.v, and the operation codes of level_bitmap.v.
constexpr int levels = 8192;
enum Op : std::uint8_t { set = 0, clear = 1, below = 2, above = 3 };

// The most clock cycles of one operation.
constexpr unsigned most_cycles = 12;

struct Step {
  std::uint8_t op;
  bool side;
  int index;
};

void showValue(const Step& s, std::ostream& out) {
  const char* names[] = {"set", "clear", "below", "above"};
  out << "{" << names[s.op] << ", side " << s.side << ", " << s.index << "}";
}

// The clock of a level_bitmap_tb.
class Bitmap {
 public:
  Bitmap() {
    bench_.clk = 0;
    bench_.start = 0;
    bench_.clear_all = 0;
    bench_.eval();
    wait_idle();  // the clear after power-on
  }

  // The result of one operation (for a search), and its clock cycles.
  struct Result {
    std::optional<int> found;
    unsigned cycles;
  };

  Result run(const Step& s) {
    bench_.op = s.op;
    bench_.side = s.side;
    bench_.index = static_cast<std::uint16_t>(s.index);
    bench_.start = 1;
    tick();
    bench_.start = 0;
    unsigned cycles = 1;
    while (!bench_.done && cycles < 1000) {
      tick();
      ++cycles;
    }
    RC_ASSERT(bench_.done != 0);
    Result result{std::nullopt, cycles};
    if (bench_.found) {
      result.found = bench_.found_index;
    }
    return result;
  }

  void clear_all() {
    bench_.clear_all = 1;
    tick();
    bench_.clear_all = 0;
    wait_idle();
  }

 private:
  void wait_idle() {
    for (int cycle = 0; cycle < 100'000 && !bench_.idle; ++cycle) {
      tick();
    }
    REQUIRE(bench_.idle != 0);
  }

  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vlevel_bitmap_tb bench_{&context_};
};

// The set levels of each side.
struct Model {
  std::array<std::set<int>, 2> sides;

  std::optional<int> below(bool side, int index) const {
    const auto& levels_of = sides[side];
    const auto next = levels_of.lower_bound(index);
    if (next == levels_of.begin()) {
      return std::nullopt;
    }
    return *std::prev(next);
  }

  std::optional<int> above(bool side, int index) const {
    const auto next = sides[side].upper_bound(index);
    if (next == sides[side].end()) {
      return std::nullopt;
    }
    return *next;
  }
};

// Indices near the ends, near one another, and anywhere.
rc::Gen<int> index() {
  return rc::gen::oneOf(rc::gen::inRange(0, levels),
                        rc::gen::inRange(0, 40),
                        rc::gen::inRange(levels - 40, levels),
                        rc::gen::inRange(4000, 4400));
}

}  // namespace

TEST_CASE("the bitmap clears a level and finds the next set level, as a set") {
  rc::prop("bitmap(steps) == set(steps), each step in a few cycles", [] {
    const auto steps = *rc::gen::container<std::vector<Step>>(
        rc::gen::build<Step>(
            rc::gen::set(&Step::op, rc::gen::inRange<std::uint8_t>(0, 4)),
            rc::gen::set(&Step::side), rc::gen::set(&Step::index, index())));
    Bitmap bitmap;
    Model model;
    for (const Step& s : steps) {
      const Bitmap::Result result = bitmap.run(s);
      RC_ASSERT(result.cycles <= most_cycles);
      switch (s.op) {
        case set:
          model.sides[s.side].insert(s.index);
          break;
        case clear:
          model.sides[s.side].erase(s.index);
          break;
        case below:
          model.sides[s.side].erase(s.index);
          RC_ASSERT(result.found == model.below(s.side, s.index));
          break;
        default:
          model.sides[s.side].erase(s.index);
          RC_ASSERT(result.found == model.above(s.side, s.index));
          break;
      }
    }
  });
}

TEST_CASE("a clear of all levels leaves no set level") {
  Bitmap bitmap;
  bitmap.run({set, false, 100});
  bitmap.run({set, true, 7000});
  bitmap.clear_all();
  REQUIRE_FALSE(bitmap.run({below, false, levels - 1}).found.has_value());
  REQUIRE_FALSE(bitmap.run({above, true, 0}).found.has_value());
}

TEST_CASE("a search clears the level of its index") {
  Bitmap bitmap;
  bitmap.run({set, false, 10});
  bitmap.run({set, false, 20});
  REQUIRE(bitmap.run({below, false, 20}).found == std::optional{10});
  REQUIRE(bitmap.run({above, false, 10}).found == std::nullopt);
}
