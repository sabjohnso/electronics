#include "Vprice_ladder_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <vector>

namespace {

// The size in price_ladder_tb.v.
constexpr std::size_t ticks = 16;

// The best level of one side: its index and its size.
struct Best {
  std::size_t index;
  std::uint32_t size;

  bool operator==(const Best&) const = default;
};

struct Top {
  std::optional<Best> bid;
  std::optional<Best> ask;

  bool operator==(const Top&) const = default;
};

// The clock of a price_ladder_tb.
class Ladder {
 public:
  Ladder() {
    bench_.clk = 0;
    bench_.start = 0;
    bench_.clear = 0;
    bench_.eval();
  }

  // A clear pulse; the memory stays as it is.
  void clear() {
    bench_.clear = 1;
    tick();
    bench_.clear = 0;
    tick();
  }

  void run(bool subtract, bool sell, std::size_t index, std::uint32_t shares) {
    bench_.subtract = subtract;
    bench_.sell = sell;
    bench_.level_index = static_cast<std::uint8_t>(index);
    bench_.shares = shares;
    bench_.start = 1;
    tick();
    bench_.start = 0;
    for (int cycle = 0; cycle < 10'000 && !bench_.done; ++cycle) {
      tick();
    }
    RC_ASSERT(bench_.done != 0);
  }

  Top top() const {
    Top result;
    if (bench_.bid_valid) {
      result.bid = Best{bench_.bid_index, bench_.bid_size};
    }
    if (bench_.ask_valid) {
      result.ask = Best{bench_.ask_index, bench_.ask_size};
    }
    return result;
  }

  std::uint32_t level(bool sell, std::size_t index) {
    bench_.peek_side = sell;
    bench_.peek_index = static_cast<std::uint8_t>(index);
    bench_.eval();
    return bench_.peek_size;
  }

 private:
  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vprice_ladder_tb bench_{&context_};
};

// The two ladders as arrays, with the best levels by a scan.
struct Model {
  std::array<std::array<std::uint32_t, ticks>, 2> sizes{};

  Top top() const {
    Top result;
    for (std::size_t i = ticks; i > 0; --i) {
      if (sizes[0][i - 1] != 0) {
        result.bid = Best{i - 1, sizes[0][i - 1]};
        break;
      }
    }
    for (std::size_t i = 0; i < ticks; ++i) {
      if (sizes[1][i] != 0) {
        result.ask = Best{i, sizes[1][i]};
        break;
      }
    }
    return result;
  }
};

struct Step {
  bool subtract;
  bool sell;
  std::uint8_t index;
  std::uint32_t shares;
};

void showValue(const Step& s, std::ostream& out) {
  out << "{" << (s.subtract ? "subtract" : "add") << ", "
      << (s.sell ? "ask" : "bid") << ", index " << int{s.index} << ", shares "
      << s.shares << "}";
}

}  // namespace

TEST_CASE("the ladder keeps the levels and the best levels of a model") {
  rc::prop("top(ladder) == top(model) and levels agree after each step", [] {
    const auto steps = *rc::gen::container<std::vector<Step>>(
        rc::gen::build<Step>(
            rc::gen::set(&Step::subtract),
            rc::gen::set(&Step::sell),
            rc::gen::set(&Step::index, rc::gen::inRange<std::uint8_t>(0, ticks)),
            rc::gen::set(&Step::shares,
                         rc::gen::inRange<std::uint32_t>(1, 100))));
    Ladder ladder;
    Model model;
    for (const Step& s : steps) {
      std::uint32_t& size = model.sizes[s.sell][s.index];
      if (!s.subtract) {
        ladder.run(false, s.sell, s.index, s.shares);
        size += s.shares;
      } else if (size != 0) {
        // The engine takes at most the shares of the level.
        const std::uint32_t taken = s.shares < size ? s.shares : size;
        ladder.run(true, s.sell, s.index, taken);
        size -= taken;
      }
      RC_ASSERT(ladder.top() == model.top());
      RC_ASSERT(ladder.level(s.sell, s.index) == size);
    }
  });
}

TEST_CASE("an empty best bid moves the best bid down to index 0") {
  Ladder ladder;
  ladder.run(false, false, 0, 5);
  ladder.run(false, false, 15, 7);
  REQUIRE(ladder.top().bid == std::optional{Best{15, 7}});
  ladder.run(true, false, 15, 7);
  REQUIRE(ladder.top().bid == std::optional{Best{0, 5}});
  ladder.run(true, false, 0, 5);
  REQUIRE_FALSE(ladder.top().bid.has_value());
}

TEST_CASE("a clear pulse leaves no best levels") {
  Ladder ladder;
  ladder.run(false, false, 3, 5);
  ladder.run(false, true, 9, 7);
  ladder.clear();
  REQUIRE(ladder.top() == Top{});
}
