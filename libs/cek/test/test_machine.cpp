#include "examples.hpp"
#include "generators.hpp"

#include <cek/image.hpp>
#include <cek/machine.hpp>
#include <cek/reference.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace {

constexpr cek::Limits large{4096, 1'000'000};

cek::Outcome run_term(const cek::Term& term, cek::Limits limits) {
  return cek::run(*cek::encode(term), limits);
}

bool machine_gave_up(cek::Result result) {
  return result == cek::Result::out_of_fuel ||
         result == cek::Result::heap_full;
}

}  // namespace

TEST_CASE("the machine gives the outcome of each example") {
  for (const cek::test::Example& example : cek::test::examples()) {
    INFO(example.name);
    CHECK(run_term(example.term, large) == example.expected);
  }
}

TEST_CASE("the machine agrees with the reference evaluator") {
  rc::prop("run(encode(term)) == evaluate(term) when both end", [] {
    const cek::Term term = *cek::test::term();
    const cek::Outcome expected = cek::evaluate(term, 10'000);
    const cek::Outcome actual = run_term(term, large);
    RC_CLASSIFY(expected.result == cek::Result::integer, "integer");
    RC_CLASSIFY(expected.result == cek::Result::function, "function");
    if (expected.result != cek::Result::out_of_fuel &&
        !machine_gave_up(actual.result)) {
      RC_ASSERT(actual == expected);
    }
  });
}

TEST_CASE("the machine stops a term that does not end") {
  REQUIRE(run_term(cek::test::omega(), {4096, 1000}) ==
          cek::Outcome{cek::Result::out_of_fuel, 0});
}

TEST_CASE("the machine counts the last transition as one step") {
  // literal 5: one transition gives the value, one gives it to the empty
  // continuation.
  REQUIRE(run_term(cek::literal(5), {4096, 1}) ==
          cek::Outcome{cek::Result::out_of_fuel, 0});
  REQUIRE(run_term(cek::literal(5), {4096, 2}) ==
          cek::Outcome{cek::Result::integer, 5});
}

TEST_CASE("the machine stops when no heap cell is free") {
  // The live cells of the sum do not fit in a half of 7 cells.
  REQUIRE(run_term(cek::test::sum_to(10), {16, 1'000'000}) ==
          cek::Outcome{cek::Result::heap_full, 0});
  // A literal needs no cell.
  REQUIRE(run_term(cek::literal(5), {1, 10}) ==
          cek::Outcome{cek::Result::integer, 5});
}

TEST_CASE("a loop in constant space runs in a small heap") {
  REQUIRE(run_term(cek::test::countdown(10'000), {64, 10'000'000}) ==
          cek::Outcome{cek::Result::integer, 0});
}

TEST_CASE("a term that does not end in constant space runs out of fuel") {
  REQUIRE(run_term(cek::test::omega(), {64, 100'000}) ==
          cek::Outcome{cek::Result::out_of_fuel, 0});
}

TEST_CASE("closures keep their environments through collections") {
  using namespace cek;
  // add_seven = (\x. \y. y + x) 7, a closure with an environment.
  const Term add_seven =
      application(lambda(lambda(add(variable(0), variable(1)))), literal(7));
  // The closure waits in a function frame during the countdown.
  const Term in_frame = application(add_seven, test::countdown(30));
  // The closure waits in an environment cell during the countdown.
  const Term in_environment = application(
      lambda(add(test::countdown(30), application(variable(0), literal(1)))),
      add_seven);
  // A lookup gives a closure that holds 9, and the term applies it.
  const Term in_value = application(
      application(lambda(application(lambda(variable(1)), literal(5))),
                  application(lambda(lambda(variable(1))), literal(9))),
      literal(0));
  for (const auto& [term, value] :
       {std::pair{in_frame, 7}, std::pair{in_environment, 8},
        std::pair{in_value, 9}}) {
    std::size_t ends = 0;
    for (std::size_t cells = 8; cells <= 64; ++cells) {
      INFO(cells << " cells");
      const Outcome outcome = run_term(term, {cells, 1'000'000});
      if (outcome.result != Result::heap_full) {
        CHECK(outcome ==
              Outcome{Result::integer, static_cast<std::uint16_t>(value)});
        ++ends;
      }
    }
    CHECK(ends > 0);
  }
}

TEST_CASE("a small heap changes the outcome only to heap_full") {
  rc::prop("run(term, small heap) is run(term, large heap) or heap_full", [] {
    const cek::Term term = *cek::test::term();
    // Halves of 1 to 19 cells: most terms that allocate cells collect.
    const auto cells = *rc::gen::inRange<std::size_t>(4, 41);
    const cek::Outcome small = run_term(term, {cells, 100'000});
    const cek::Outcome large = run_term(term, {4096, 100'000});
    RC_ASSERT(small == large || small.result == cek::Result::heap_full);
  });
}

TEST_CASE("the machine refuses an image that is not a term") {
  REQUIRE(cek::run(std::vector<std::uint16_t>{0xe000}, large) ==
          cek::Outcome{cek::Result::bad_term, 0});
  REQUIRE(cek::run(std::vector<std::uint16_t>{}, large) ==
          cek::Outcome{cek::Result::bad_term, 0});
  // A literal with no value word.
  REQUIRE(cek::run(std::vector<std::uint16_t>{0x6000}, large) ==
          cek::Outcome{cek::Result::bad_term, 0});
}

TEST_CASE("the machine ends on any image") {
  rc::prop("run(words) ends, and only an integer has a value", [](
      const std::vector<std::uint16_t>& words) {
    const cek::Outcome outcome = cek::run(words, {64, 10'000});
    RC_ASSERT(outcome.result == cek::Result::integer || outcome.value == 0);
  });
}
