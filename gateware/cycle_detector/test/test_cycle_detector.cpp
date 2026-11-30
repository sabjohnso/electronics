#include "Vcycle_detector_tb.h"
#include "generators.hpp"

#include <brians_brain/grid.hpp>
#include <torus/cycle.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>

namespace {

// The size in cycle_detector_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// The test gives up after this many generations.
constexpr std::size_t generation_limit = 10'000;

// The clock of a cycle_detector_tb.  Each generation writes its cells in
// the order of the addresses, as the loader and the stepper do.
class Detector {
 public:
  Detector() {
    bench_.clk = 0;
    bench_.cell_we = 0;
    bench_.generation_done = 0;
    bench_.eval();
  }

  // The cells of one generation, <gap> clock cycles apart (1 for the
  // loader, 27 for the stepper), then the done pulse in the next cycle.
  void generation(const brians_brain::Grid& grid, std::size_t gap) {
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.cell_we = 1;
        bench_.cell_addr = static_cast<std::uint8_t>(y * width + x);
        bench_.cell_data = static_cast<std::uint8_t>(grid.at(x, y));
        tick();
        bench_.cell_we = 0;
        for (std::size_t idle = 1; idle < gap; ++idle) {
          tick();
        }
      }
    }
    bench_.generation_done = 1;
    tick();
    bench_.generation_done = 0;
    // The stepper starts the next generation a few cycles later.
    for (int idle = 0; idle < 4; ++idle) {
      tick();
    }
  }

  bool periodic() const { return bench_.periodic != 0; }
  std::size_t period() const { return bench_.period; }

 private:
  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vcycle_detector_tb bench_{&context_};
};

}  // namespace

TEST_CASE("the detector finds the cycle of Brian's Brain as find_cycle") {
  rc::prop("periodic after generation t, with the period of find_cycle", [] {
    const brians_brain::Grid start =
        *brians_brain::test::grid_of_size(width, height);
    const torus::Cycle expected = torus::find_cycle(
        start, [](const brians_brain::Grid& grid) {
          return brians_brain::step(grid);
        });
    RC_PRE(expected.generation < generation_limit);
    Detector detector;
    detector.generation(start, 1);
    brians_brain::Grid grid = start;
    for (std::size_t generation = 1; generation < expected.generation;
         ++generation) {
      grid = brians_brain::step(grid);
      detector.generation(grid, 27);
      RC_ASSERT(!detector.periodic());
    }
    detector.generation(brians_brain::step(grid), 27);
    RC_ASSERT(detector.periodic());
    RC_ASSERT(detector.period() == expected.period);
  });
}
