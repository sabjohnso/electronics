#include "Vcek_tb.h"
#include "examples.hpp"
#include "generators.hpp"

#include <cek/image.hpp>
#include <cek/machine.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace {

// The heaps of the three machines in cek_tb.v, in the order of heap_select.
constexpr std::size_t large_heap = 4096;
constexpr std::size_t small_heap = 64;
constexpr std::size_t tiny_heap = 12;

// The gateware gives up after this many clock cycles; no test gets close.
constexpr std::size_t cycle_limit = 50'000'000;

std::optional<cek::Outcome> run_gateware(std::span<const std::uint16_t> image,
                                         std::uint32_t fuel,
                                         std::size_t heap_cells = large_heap);

cek::Outcome run_model(std::span<const std::uint16_t> image,
                       std::uint32_t fuel,
                       std::size_t heap_cells = large_heap) {
  return cek::run(image, {heap_cells, fuel});
}

rc::Gen<std::size_t> heap_size() {
  return rc::gen::element(tiny_heap, small_heap, large_heap);
}

std::uint8_t heap_select(std::size_t heap_cells) {
  return heap_cells == small_heap ? 1 : heap_cells == tiny_heap ? 2 : 0;
}

}  // namespace

TEST_CASE("the gateware gives the outcome of each example") {
  for (const cek::test::Example& example : cek::test::examples()) {
    INFO(example.name);
    const cek::Image image = *cek::encode(example.term);
    CHECK(run_gateware(image, 1'000'000) == example.expected);
  }
}

TEST_CASE("the gateware agrees with the C++ machine on terms") {
  rc::prop("gateware(term, fuel) == machine(term, fuel)", [] {
    const cek::Image image = *cek::encode(*cek::test::term());
    // Small fuel stops the machines at many points; large fuel lets most
    // terms end.
    const std::uint32_t fuel =
        *rc::gen::oneOf(rc::gen::inRange<std::uint32_t>(0, 300),
                        rc::gen::just<std::uint32_t>(1'000'000));
    const std::size_t cells = *heap_size();
    const cek::Outcome expected = run_model(image, fuel, cells);
    RC_CLASSIFY(expected.result == cek::Result::integer, "integer");
    RC_CLASSIFY(expected.result == cek::Result::out_of_fuel, "out of fuel");
    RC_CLASSIFY(cells != large_heap, "small heap");
    RC_ASSERT(run_gateware(image, fuel, cells) == std::optional{expected});
  });
}

TEST_CASE("the gateware agrees with the C++ machine on any words") {
  rc::prop("gateware(words) == machine(words)",
           [](const std::vector<std::uint16_t>& words) {
             RC_PRE(words.size() <= cek::max_image_words);
             const std::size_t cells = *heap_size();
             RC_ASSERT(run_gateware(words, 2000, cells) ==
                       std::optional{run_model(words, 2000, cells)});
           });
}

TEST_CASE("the gateware adds and subtracts modulo 2^16") {
  rc::prop("a + b and a - b wrap", [](std::uint16_t a, std::uint16_t b) {
    const auto sum = *cek::encode(cek::add(cek::literal(a), cek::literal(b)));
    const auto difference =
        *cek::encode(cek::sub(cek::literal(a), cek::literal(b)));
    RC_ASSERT(run_gateware(sum, 100) ==
              (std::optional{cek::Outcome{
                  cek::Result::integer, static_cast<std::uint16_t>(a + b)}}));
    RC_ASSERT(run_gateware(difference, 100) ==
              (std::optional{cek::Outcome{
                  cek::Result::integer, static_cast<std::uint16_t>(a - b)}}));
  });
}

TEST_CASE("the gateware runs a loop in constant space in a small heap") {
  // 2000 iterations fill the 31 cells of a half many times.
  const cek::Image image = *cek::encode(cek::test::countdown(2000));
  REQUIRE(run_gateware(image, 10'000'000, small_heap) ==
          cek::Outcome{cek::Result::integer, 0});
}

TEST_CASE("the gateware keeps closures through collections") {
  using namespace cek;
  const Term add_seven =
      application(lambda(lambda(add(variable(0), variable(1)))), literal(7));
  const Term in_frame = application(add_seven, test::countdown(30));
  const Term in_environment = application(
      lambda(add(test::countdown(30), application(variable(0), literal(1)))),
      add_seven);
  REQUIRE(run_gateware(*encode(in_frame), 1'000'000, small_heap) ==
          Outcome{Result::integer, 7});
  REQUIRE(run_gateware(*encode(in_environment), 1'000'000, small_heap) ==
          Outcome{Result::integer, 8});
}

TEST_CASE("the gateware stops when no heap cell is free") {
  // The live cells of the sum of 1 to 100 do not fit in a half of 31 cells.
  const cek::Image image = *cek::encode(cek::test::sum_to(100));
  REQUIRE(run_gateware(image, 10'000'000, small_heap) ==
          cek::Outcome{cek::Result::heap_full, 0});
}

namespace {

// The clock of a cek_tb.
class Bench {
 public:
  Bench() : bench_{&context_} {
    bench_.clk = 0;
    bench_.load_we = 0;
    bench_.start = 0;
    bench_.eval();
  }

  void load(std::span<const std::uint16_t> image) {
    for (std::size_t address = 0; address < image.size(); ++address) {
      bench_.load_we = 1;
      bench_.load_addr = static_cast<std::uint16_t>(address);
      bench_.load_data = image[address];
      tick();
    }
    bench_.load_we = 0;
    bench_.image_size = static_cast<std::uint16_t>(image.size());
  }

  std::optional<cek::Outcome> run(std::uint32_t fuel, std::uint8_t select) {
    bench_.fuel = fuel;
    bench_.heap_select = select;
    bench_.start = 1;
    tick();
    bench_.start = 0;
    for (std::size_t cycle = 0; cycle < cycle_limit; ++cycle) {
      if (bench_.done) {
        return cek::Outcome{static_cast<cek::Result>(bench_.result),
                            bench_.value};
      }
      tick();
    }
    return std::nullopt;
  }

 private:
  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vcek_tb bench_;
};

std::optional<cek::Outcome> run_gateware(std::span<const std::uint16_t> image,
                                         std::uint32_t fuel,
                                         std::size_t heap_cells) {
  Bench bench;
  bench.load(image);
  return bench.run(fuel, heap_select(heap_cells));
}

}  // namespace
