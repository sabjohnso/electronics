#include "Vtick_divider_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <array>
#include <cstdint>
#include <vector>

namespace {

// The divisor and the quotient bits in each clock cycle of
// tick_divider_tb.v.
constexpr std::uint32_t divisor = 100;
constexpr std::array<unsigned, 4> steps{1, 2, 4, 8};

struct Division {
  std::uint32_t quotient;
  bool exact;
  unsigned cycles;  // from the start to ready
};

// The four divisions of <dividend>, one for each instance.
std::array<Division, 4> divide(std::uint32_t dividend) {
  VerilatedContext context;
  Vtick_divider_tb bench{&context};
  const auto tick = [&bench] {
    bench.clk = 1;
    bench.eval();
    bench.clk = 0;
    bench.eval();
  };
  bench.clk = 0;
  bench.start = 1;
  bench.dividend = dividend;
  bench.eval();
  tick();
  bench.start = 0;
  bench.dividend = 0;  // the divider keeps its own copy
  std::array<Division, 4> divisions{};
  std::array<bool, 4> done{};
  for (unsigned cycle = 1; cycle <= 40; ++cycle) {
    tick();
    for (std::size_t i = 0; i < divisions.size(); ++i) {
      if (!done[i] && ((bench.ready >> i) & 1)) {
        done[i] = true;
        const std::uint32_t quotients[] = {bench.quotient_1, bench.quotient_2,
                                           bench.quotient_4, bench.quotient_8};
        divisions[i] = {quotients[i], ((bench.exact >> i) & 1) != 0, cycle};
      }
    }
  }
  return divisions;
}

}  // namespace

TEST_CASE("the divider gives the quotient and the exactness of a division") {
  rc::prop("q == d / 100 and exact == (d % 100 == 0), in 32 / steps cycles",
           [] {
             const std::uint32_t dividend = *rc::gen::oneOf(
                 rc::gen::arbitrary<std::uint32_t>(),
                 rc::gen::map(rc::gen::arbitrary<std::uint32_t>(),
                              [](std::uint32_t q) { return q / divisor * divisor; }),
                 rc::gen::elementOf(std::vector<std::uint32_t>{0, 99, 100, 101, 0xffffffff}));
             const std::array<Division, 4> divisions = divide(dividend);
             for (std::size_t i = 0; i < steps.size(); ++i) {
               RC_ASSERT(divisions[i].quotient == dividend / divisor);
               RC_ASSERT(divisions[i].exact == (dividend % divisor == 0));
               RC_ASSERT(divisions[i].cycles == 32 / steps[i]);
             }
           });
}
