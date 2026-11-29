#include "examples.hpp"
#include "generators.hpp"

#include <cek/image.hpp>
#include <cek/machine.hpp>
#include <cek/reference.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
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
  // The sum needs more than 15 cells; cell 0 is the empty pointer.
  REQUIRE(run_term(cek::test::sum_to(10), {16, 1'000'000}) ==
          cek::Outcome{cek::Result::heap_full, 0});
  // A literal needs no cell.
  REQUIRE(run_term(cek::literal(5), {1, 10}) ==
          cek::Outcome{cek::Result::integer, 5});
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
