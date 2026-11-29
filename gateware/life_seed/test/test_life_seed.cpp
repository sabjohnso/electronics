#include "Vlife_seed_tb.h"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <vector>

namespace {

// The size in life_seed_tb.v.
constexpr std::size_t cells = 20 * 15;

// What the seed did: the number of writes to each address, the value of the
// last write to each address, and the number of done pulses.
struct Run {
  std::vector<int> writes = std::vector<int>(cells, 0);
  std::vector<bool> alive = std::vector<bool>(cells, false);
  int done_pulses = 0;
  bool write_after_done = false;
};

// The clock of a life_seed_tb, with a record of its writes.
class Bench {
 public:
  Run seed() {
    seeder_.clk = 0;
    seeder_.start = 1;
    seeder_.eval();
    tick();
    seeder_.start = 0;
    for (std::size_t cycle = 0; cycle < 10 * cells; ++cycle) {
      tick();
    }
    return run_;
  }

 private:
  void tick() {
    seeder_.clk = 1;
    seeder_.eval();
    seeder_.clk = 0;
    seeder_.eval();
    if (seeder_.write_enable) {
      run_.write_after_done = run_.write_after_done || run_.done_pulses > 0;
      if (seeder_.write_addr < cells) {
        ++run_.writes[seeder_.write_addr];
        run_.alive[seeder_.write_addr] = seeder_.write_data != 0;
      }
    }
    if (seeder_.done) {
      ++run_.done_pulses;
    }
  }

  VerilatedContext context_;
  Vlife_seed_tb seeder_{&context_};
  Run run_;
};

}  // namespace

TEST_CASE("the seed writes each cell once, then pulses done once") {
  const Run run = Bench{}.seed();
  REQUIRE(run.writes == std::vector<int>(cells, 1));
  REQUIRE(run.done_pulses == 1);
  REQUIRE_FALSE(run.write_after_done);
}

TEST_CASE("the seed gives between 1/5 and 1/2 live cells") {
  const Run run = Bench{}.seed();
  std::size_t live = 0;
  for (bool alive : run.alive) {
    live += alive ? 1 : 0;
  }
  REQUIRE(live * 5 >= cells);
  REQUIRE(live * 2 <= cells);
}
