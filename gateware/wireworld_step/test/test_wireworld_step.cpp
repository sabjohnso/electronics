#include "Vwireworld_step_tb.h"
#include "generators.hpp"

#include <wireworld/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace {

// The size in wireworld_step_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// The gateware gives up after this many clock cycles for one generation.
constexpr std::size_t cycle_limit = 100'000;

// The clock of a wireworld_step_tb.
class Bench {
 public:
  Bench() {
    bench_.clk = 0;
    bench_.load_we = 0;
    bench_.start = 0;
    bench_.eval();
  }

  void load(const wireworld::Grid& grid) {
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.load_we = 1;
        bench_.load_addr = static_cast<std::uint8_t>(y * width + x);
        bench_.load_data = static_cast<std::uint8_t>(grid.at(x, y));
        tick();
      }
    }
    bench_.load_we = 0;
  }

  // Starts one generation; the next grid when <done> comes, or nothing.
  std::optional<wireworld::Grid> step() {
    bench_.start = 1;
    tick();
    bench_.start = 0;
    for (std::size_t cycle = 0; cycle < cycle_limit; ++cycle) {
      if (bench_.done) {
        return next();
      }
      tick();
    }
    return std::nullopt;
  }

 private:
  wireworld::Grid next() {
    wireworld::Grid grid{width, height};
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.peek_addr = static_cast<std::uint8_t>(y * width + x);
        bench_.eval();
        grid.set(x, y, static_cast<wireworld::Cell>(bench_.peek_data));
      }
    }
    return grid;
  }

  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vwireworld_step_tb bench_{&context_};
};

}  // namespace

TEST_CASE("the gateware computes the next generation as wireworld::step") {
  rc::prop("gateware(g) == step(g)", [] {
    const wireworld::Grid grid =
        *wireworld::test::grid_of_size(width, height);
    Bench bench;
    bench.load(grid);
    RC_ASSERT(bench.step() == std::optional{wireworld::step(grid)});
  });
}

TEST_CASE("the gateware computes generation after generation") {
  rc::prop("gateware^n(g) == step^n(g)", [] {
    wireworld::Grid grid = *wireworld::test::grid_of_size(width, height);
    const auto generations = *rc::gen::inRange(1, 6);
    Bench bench;
    for (int generation = 0; generation < generations; ++generation) {
      bench.load(grid);
      const auto next = bench.step();
      grid = wireworld::step(grid);
      RC_ASSERT(next == std::optional{grid});
    }
  });
}
