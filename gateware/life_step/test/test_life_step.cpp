#include "Vlife_step_tb.h"
#include "generators.hpp"

#include <life/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace {

// The size in life_step_tb.v.
constexpr std::size_t width = 7;
constexpr std::size_t height = 5;

// The gateware gives up after this many clock cycles for one generation.
constexpr std::size_t cycle_limit = 100'000;

// The two rules of the steppers in life_step_tb.v.
const std::vector<std::pair<const char*, life::Rule>> rules{
    {"conway", life::conway}, {"seeds", life::seeds}};

// The clock of a life_step_tb, with the stepper of <rule>.
class Bench {
 public:
  explicit Bench(life::Rule rule) : bench_{&context_} {
    bench_.clk = 0;
    bench_.load_we = 0;
    bench_.start = 0;
    bench_.use_seeds = rule.birth == life::seeds.birth;
    bench_.eval();
  }

  void load(const life::Grid& grid) {
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.load_we = 1;
        bench_.load_addr = static_cast<std::uint8_t>(y * width + x);
        bench_.load_data = grid.alive(x, y);
        tick();
      }
    }
    bench_.load_we = 0;
  }

  // Starts one generation; the next grid when <done> comes, or nothing.
  std::optional<life::Grid> step() {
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
  life::Grid next() {
    life::Grid grid{width, height};
    for (std::size_t y = 0; y < height; ++y) {
      for (std::size_t x = 0; x < width; ++x) {
        bench_.peek_addr = static_cast<std::uint8_t>(y * width + x);
        bench_.eval();
        grid.set(x, y, bench_.peek_data != 0);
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
  Vlife_step_tb bench_;
};

}  // namespace

TEST_CASE("the gateware computes the next generation as life::step") {
  for (const auto& [name, rule] : rules) {
    INFO(name);
    rc::prop("gateware(g) == step(g, rule)", [rule = rule] {
      const life::Grid grid = *life::test::grid_of_size(width, height);
      Bench bench{rule};
      bench.load(grid);
      RC_ASSERT(bench.step() == std::optional{life::step(grid, rule)});
    });
  }
}

TEST_CASE("the gateware computes generation after generation") {
  for (const auto& [name, rule] : rules) {
    INFO(name);
    rc::prop("gateware^n(g) == step^n(g, rule)", [rule = rule] {
      life::Grid grid = *life::test::grid_of_size(width, height);
      const auto generations = *rc::gen::inRange(1, 6);
      Bench bench{rule};
      for (int generation = 0; generation < generations; ++generation) {
        bench.load(grid);
        const auto next = bench.step();
        grid = life::step(grid, rule);
        RC_ASSERT(next == std::optional{grid});
      }
    });
  }
}
