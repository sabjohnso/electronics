#include "Vlife_engine_tb.h"
#include "generators.hpp"

#include <life/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace {

// The size in life_engine_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// More clock cycles than the seed or one generation needs.
constexpr std::size_t long_frame = 5000;

// A seed for the tests that do not depend on its value.
constexpr std::uint16_t any_seed = 0xace1;

// The clock of a life_engine_tb, with a reader for the display port.  The
// engine gets <seed> after a few cycles, as from oscillator_seed.
class Engine {
 public:
  explicit Engine(std::uint16_t seed = any_seed, bool use_seeds = false) {
    bench_.clk = 0;
    bench_.frame_done = 0;
    bench_.seed_valid = 0;
    bench_.use_seeds = use_seeds;
    bench_.eval();
    wait(10);
    bench_.seed = seed;
    bench_.seed_valid = 1;
    tick();
    bench_.seed_valid = 0;
  }

  void wait(std::size_t cycles) {
    for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
      tick();
    }
  }

  void frame_done() {
    bench_.frame_done = 1;
    tick();
    bench_.frame_done = 0;
  }

  // The grid at the display port; one read for each cell.
  life::Grid shown() {
    life::Grid grid{width, height};
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.cell_addr = static_cast<std::uint8_t>(y * width + x);
        tick();
        tick();
        grid.set(x, y, bench_.cell_alive != 0);
      }
    }
    return grid;
  }

 private:
  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vlife_engine_tb bench_{&context_};
};

}  // namespace

TEST_CASE("with long frames, each frame shows the next generation") {
  for (const auto& [use_seeds, rule] :
       {std::pair{false, life::conway}, std::pair{true, life::seeds}}) {
    INFO((use_seeds ? "seeds" : "conway"));
    Engine engine{any_seed, use_seeds};
    engine.wait(long_frame);
    life::Grid previous = engine.shown();
    REQUIRE_FALSE(previous == life::Grid{width, height});
    for (int frame = 0; frame < 10; ++frame) {
      engine.wait(long_frame);
      engine.frame_done();
      const life::Grid shown = engine.shown();
      REQUIRE(shown == life::step(previous, rule));
      previous = shown;
    }
  }
}

TEST_CASE("with short frames, a frame shows the grid before or its step") {
  rc::prop("shown is previous or step(previous)",
           [](const std::vector<std::uint8_t>& gaps) {
             Engine engine;
             engine.wait(long_frame);
             life::Grid previous = engine.shown();
             for (std::uint8_t gap : gaps) {
               engine.wait(gap * 8U);
               engine.frame_done();
               const life::Grid shown = engine.shown();
               RC_ASSERT(shown == previous || shown == life::step(previous));
               previous = shown;
             }
           });
}

TEST_CASE("the first grid depends only on the seed") {
  rc::prop("first(a) == first(b) exactly when a == b",
           [](std::uint16_t a, std::uint16_t b) {
             RC_PRE(a != 0 && b != 0);
             Engine first{a};
             Engine second{b};
             first.wait(long_frame);
             second.wait(long_frame);
             RC_ASSERT((first.shown() == second.shown()) == (a == b));
           });
}
