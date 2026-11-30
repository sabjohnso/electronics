#include "Vbrain_engine_tb.h"
#include "generators.hpp"

#include <brians_brain/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>

namespace {

// The size in brain_engine_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// More clock cycles than the seed or one generation needs.
constexpr std::size_t long_frame = 5000;

// A seed for the tests that do not depend on its value.
constexpr std::uint16_t any_seed = 0xace1;

// The clock of a brain_engine_tb, with a reader for the display port.  The
// engine gets <seed> after a few cycles, as from oscillator_seed.
class Engine {
 public:
  explicit Engine(std::uint16_t seed = any_seed) {
    bench_.clk = 0;
    bench_.frame_done = 0;
    bench_.seed_valid = 0;
    bench_.run_free = 0;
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

  void run_free(bool on) { bench_.run_free = on; }

  void frame_done() {
    bench_.frame_done = 1;
    tick();
    bench_.frame_done = 0;
  }

  // The grid at the display port; one read for each cell.
  brians_brain::Grid shown() {
    brians_brain::Grid grid{width, height};
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.cell_addr = static_cast<std::uint8_t>(y * width + x);
        tick();
        tick();
        grid.set(x, y, static_cast<brians_brain::Cell>(bench_.cell_data));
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
  Vbrain_engine_tb bench_{&context_};
};

bool has_on_cell(const brians_brain::Grid& grid) {
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      if (grid.at(x, y) == brians_brain::Cell::on) {
        return true;
      }
    }
  }
  return false;
}

}  // namespace

TEST_CASE("the first Brian's Brain grid has only off and on cells") {
  rc::prop("first(seed) has no dying cell", [](std::uint16_t seed) {
    RC_PRE(seed != 0);
    Engine engine{seed};
    engine.wait(long_frame);
    const brians_brain::Grid first = engine.shown();
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        RC_ASSERT(first.at(x, y) != brians_brain::Cell::dying);
      }
    }
  });
}

TEST_CASE("the first Brian's Brain grid depends only on the seed") {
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

TEST_CASE("with long frames, each frame shows the next Brian's Brain grid") {
  Engine engine;
  engine.wait(long_frame);
  brians_brain::Grid previous = engine.shown();
  REQUIRE(has_on_cell(previous));
  for (int frame = 0; frame < 10; ++frame) {
    engine.wait(long_frame);
    engine.frame_done();
    const brians_brain::Grid shown = engine.shown();
    REQUIRE(shown == brians_brain::step(previous));
    previous = shown;
  }
}

TEST_CASE("with run_free, the grids change without frame_done") {
  // 20 long frames: more than one generation, and no frame_done.
  Engine engine;
  engine.wait(long_frame);
  const brians_brain::Grid first = engine.shown();
  engine.run_free(true);
  engine.wait(20 * long_frame);
  engine.run_free(false);
  engine.wait(long_frame);
  const brians_brain::Grid shown = engine.shown();
  brians_brain::Grid expected = brians_brain::step(first);
  bool found = false;
  for (int generation = 2; generation <= 40 && !found; ++generation) {
    expected = brians_brain::step(expected);
    found = shown == expected;
  }
  REQUIRE(found);
}
