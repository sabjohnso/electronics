#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

#include "adder.h"

TEST_CASE("one plus one is two") { REQUIRE(add(1, 1) == 2); }

// 16-bit inputs keep the int sum from overflowing.
TEST_CASE("addition is commutative") {
  rc::prop("a + b == b + a", [](std::int16_t a, std::int16_t b) {
    RC_ASSERT(add(a, b) == add(b, a));
  });
}

// A false property: the fixture expects this test to fail, which shows that
// RapidCheck reports a failing property to Catch2.
TEST_CASE("addition is the identity") {
  rc::prop("a + b == a", [](std::int16_t a, std::int16_t b) {
    RC_ASSERT(add(a, b) == a);
  });
}
