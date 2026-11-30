#include "Vbrain_cycle_engine_tb.h"
#include "generators.hpp"

#include <brians_brain/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>

namespace {

// The size in brain_cycle_engine_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// More clock cycles than the seed or one generation needs.
constexpr std::size_t long_frame = 5000;

// The test gives up the search after this many long frames.
constexpr std::size_t search_limit = 2000;

// The clock of a brain_cycle_engine_tb, with a reader for the display
// port.  The engine gets <seed> after a few cycles, as from oscillator_seed.
class Engine {
 public:
  explicit Engine(std::uint16_t seed) {
    bench_.clk = 0;
    bench_.frame_done = 0;
    bench_.seed_valid = 0;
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

  // Waits for <periodic>; false if it does not come.
  bool search() {
    for (std::size_t frame = 0; frame < search_limit; ++frame) {
      if (bench_.periodic) {
        return true;
      }
      wait(long_frame);
    }
    return false;
  }

  void frame_done() {
    bench_.frame_done = 1;
    tick();
    bench_.frame_done = 0;
  }

  std::size_t period() const { return bench_.period; }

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

  // The grid of the next long frame.
  brians_brain::Grid next_frame() {
    wait(long_frame);
    frame_done();
    wait(long_frame);
    return shown();
  }

 private:
  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vbrain_cycle_engine_tb bench_{&context_};
};

}  // namespace

TEST_CASE("after the search, each frame shows the next generation") {
  rc::prop("shown(n + 1) == step(shown(n))", [](std::uint16_t seed) {
    RC_PRE(seed != 0);
    Engine engine{seed};
    RC_ASSERT(engine.search());
    engine.wait(long_frame);
    brians_brain::Grid previous = engine.shown();
    for (int frame = 0; frame < 5; ++frame) {
      const brians_brain::Grid shown = engine.next_frame();
      RC_ASSERT(shown == brians_brain::step(previous));
      previous = shown;
    }
  });
}

TEST_CASE("after the search, the frames repeat with the found period") {
  rc::prop("shown(p) == shown(0), and shown(k) != shown(0) for 0 < k < p",
           [](std::uint16_t seed) {
             RC_PRE(seed != 0);
             Engine engine{seed};
             RC_ASSERT(engine.search());
             engine.wait(long_frame);
             const brians_brain::Grid first = engine.shown();
             const std::size_t period = engine.period();
             RC_ASSERT(period >= 1U);
             for (std::size_t frame = 1; frame < period; ++frame) {
               RC_ASSERT(!(engine.next_frame() == first));
             }
             RC_ASSERT(engine.next_frame() == first);
           });
}
