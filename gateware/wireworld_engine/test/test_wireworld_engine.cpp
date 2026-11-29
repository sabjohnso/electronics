#include "Vwireworld_engine_tb.h"
#include "generators.hpp"

#include <wireworld/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>

namespace {

// The size in wireworld_engine_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// More clock cycles than the load or one generation needs.
constexpr std::size_t long_frame = 5000;

// The clock of a wireworld_engine_tb, with a reader for the display port.
// The engine starts from <start_grid>.
class Engine {
 public:
  explicit Engine(const wireworld::Grid& start_grid) {
    bench_.clk = 0;
    bench_.start = 0;
    bench_.frame_done = 0;
    bench_.start_we = 0;
    bench_.eval();
    write_start_memory(start_grid);
    bench_.start = 1;
    tick();
    bench_.start = 0;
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
  wireworld::Grid shown() {
    wireworld::Grid grid{width, height};
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.cell_addr = static_cast<std::uint8_t>(y * width + x);
        tick();
        tick();
        grid.set(x, y, static_cast<wireworld::Cell>(bench_.cell_data));
      }
    }
    return grid;
  }

 private:
  void write_start_memory(const wireworld::Grid& grid) {
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.start_we = 1;
        bench_.start_addr = static_cast<std::uint8_t>(y * width + x);
        bench_.start_cell = static_cast<std::uint8_t>(grid.at(x, y));
        tick();
      }
    }
    bench_.start_we = 0;
  }

  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vwireworld_engine_tb bench_{&context_};
};

}  // namespace

TEST_CASE("the first frame shows the start grid") {
  rc::prop("shown == start", [] {
    const wireworld::Grid start =
        *wireworld::test::grid_of_size(width, height);
    Engine engine{start};
    engine.wait(long_frame);
    RC_ASSERT(engine.shown() == start);
  });
}

TEST_CASE("with long frames, each frame shows the next Wireworld generation") {
  rc::prop("shown after frame n == step^n(start)", [] {
    wireworld::Grid expected = *wireworld::test::grid_of_size(width, height);
    Engine engine{expected};
    engine.wait(long_frame);
    for (int frame = 0; frame < 5; ++frame) {
      engine.frame_done();
      engine.wait(long_frame);
      expected = wireworld::step(expected);
      RC_ASSERT(engine.shown() == expected);
    }
  });
}
