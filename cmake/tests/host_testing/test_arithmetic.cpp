#include <catch2/catch_test_macros.hpp>

#include "adder.h"

TEST_CASE("one plus one is two") { REQUIRE(add(1, 1) == 2); }
