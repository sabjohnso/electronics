#include "generators.hpp"

#include <cek/image.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

using cek::Image;

TEST_CASE("the image of (\\x. x) 7 has the documented words") {
  // [application | argument at 3], [lambda], [variable 0], [literal], [7]
  const Image expected{0x4003, 0x2000, 0x0000, 0x6000, 7};
  REQUIRE(cek::encode(cek::application(cek::lambda(cek::variable(0)),
                                       cek::literal(7))) == expected);
}

TEST_CASE("the image of if_zero has both branch addresses") {
  // [if_zero | zero at 4], [other at 6], [literal], [0], [literal], [1],
  // [literal], [2]
  const Image expected{0xc004, 6, 0x6000, 0, 0x6000, 1, 0x6000, 2};
  REQUIRE(cek::encode(cek::if_zero(cek::literal(0), cek::literal(1),
                                   cek::literal(2))) == expected);
}

TEST_CASE("decode is the inverse of encode") {
  rc::prop("decode(encode(term)) == term", [] {
    const cek::Term term = *cek::test::term();
    const auto image = cek::encode(term);
    RC_ASSERT(image.has_value());
    RC_ASSERT(cek::decode(*image) == term);
  });
}

TEST_CASE("encode refuses an index that does not fit in 13 bits") {
  REQUIRE_FALSE(cek::encode(cek::variable(8192)).has_value());
  REQUIRE(cek::encode(cek::variable(8191)).has_value());
}

TEST_CASE("decode refuses words that are not a term") {
  REQUIRE_FALSE(cek::decode(std::vector<std::uint16_t>{}).has_value());
  REQUIRE_FALSE(cek::decode(std::vector<std::uint16_t>{0xe000}).has_value());
  // A literal with no value word.
  REQUIRE_FALSE(cek::decode(std::vector<std::uint16_t>{0x6000}).has_value());
  // An application whose argument address points back to the node.
  REQUIRE_FALSE(
      cek::decode(std::vector<std::uint16_t>{0x4000, 0x0000}).has_value());
}
