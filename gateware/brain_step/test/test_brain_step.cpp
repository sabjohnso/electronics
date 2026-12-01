#include "Vbrain_step_tb.h"
#include "generators.hpp"

#include <brians_brain/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace {

// The size in brain_step_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// The gateware gives up after this many clock cycles for one generation.
constexpr std::size_t cycle_limit = 100'000;

// The clock of a brain_step_tb.
class Bench {
 public:
  Bench() {
    bench_.clk = 0;
    bench_.load_we = 0;
    bench_.start = 0;
    bench_.eval();
  }

  void load(const brians_brain::Grid& grid) {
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
  std::optional<brians_brain::Grid> step() {
    bench_.start = 1;
    tick();
    bench_.start = 0;
    for (std::size_t cycle = 0; cycle < cycle_limit; ++cycle) {
      if (bench_.done) {
        cycles_ = cycle + 1;
        return next();
      }
      tick();
    }
    return std::nullopt;
  }

  // The clock cycles of the last generation, from start to done.
  std::size_t cycles() const { return cycles_; }

 private:
  brians_brain::Grid next() {
    brians_brain::Grid grid{width, height};
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.peek_addr = static_cast<std::uint8_t>(y * width + x);
        bench_.eval();
        grid.set(x, y, static_cast<brians_brain::Cell>(bench_.peek_data));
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
  Vbrain_step_tb bench_{&context_};
  std::size_t cycles_ = 0;
};

}  // namespace

TEST_CASE("the gateware computes the next generation as brians_brain::step") {
  rc::prop("gateware(g) == step(g)", [] {
    const brians_brain::Grid grid =
        *brians_brain::test::grid_of_size(width, height);
    Bench bench;
    bench.load(grid);
    RC_ASSERT(bench.step() == std::optional{brians_brain::step(grid)});
  });
}

TEST_CASE("the gateware computes generation after generation") {
  rc::prop("gateware^n(g) == step^n(g)", [] {
    brians_brain::Grid grid = *brians_brain::test::grid_of_size(width, height);
    const auto generations = *rc::gen::inRange(1, 6);
    Bench bench;
    for (int generation = 0; generation < generations; ++generation) {
      bench.load(grid);
      const auto next = bench.step();
      grid = brians_brain::step(grid);
      RC_ASSERT(next == std::optional{grid});
    }
  });
}

TEST_CASE("a generation takes fewer than 5 clock cycles for each cell") {
  Bench bench;
  bench.load(brians_brain::Grid{width, height});
  REQUIRE(bench.step().has_value());
  INFO("cycles: " << bench.cycles());
  REQUIRE(bench.cycles() < 5 * width * height);
}
