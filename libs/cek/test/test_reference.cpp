#include "examples.hpp"

#include <cek/reference.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

TEST_CASE("the reference evaluator gives the outcome of each example") {
  for (const cek::test::Example& example : cek::test::examples()) {
    INFO(example.name);
    CHECK(cek::evaluate(example.term, 100'000) == example.expected);
  }
}

TEST_CASE("the reference evaluator stops a term that does not end") {
  REQUIRE(cek::evaluate(cek::test::omega(), 1000) ==
          cek::Outcome{cek::Result::out_of_fuel, 0});
}

TEST_CASE("the reference evaluator adds and subtracts modulo 2^16") {
  rc::prop("a + b and a - b wrap", [](std::uint16_t a, std::uint16_t b) {
    RC_ASSERT(cek::evaluate(cek::add(cek::literal(a), cek::literal(b)), 10) ==
              (cek::Outcome{cek::Result::integer,
                            static_cast<std::uint16_t>(a + b)}));
    RC_ASSERT(cek::evaluate(cek::sub(cek::literal(a), cek::literal(b)), 10) ==
              (cek::Outcome{cek::Result::integer,
                            static_cast<std::uint16_t>(a - b)}));
  });
}
