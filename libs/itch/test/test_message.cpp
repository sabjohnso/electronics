#include "generators.hpp"

#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace {

// The length of each type of the subset, from the specification.
std::size_t expected_length(const itch::Message& message) {
  if (const auto* add = std::get_if<itch::AddOrder>(&message)) {
    return add->attribution ? 40 : 36;
  }
  if (const auto* executed = std::get_if<itch::OrderExecuted>(&message)) {
    return executed->with_price ? 36 : 31;
  }
  if (std::holds_alternative<itch::OrderCancel>(message)) {
    return 23;
  }
  if (std::holds_alternative<itch::OrderDelete>(message)) {
    return 19;
  }
  if (std::holds_alternative<itch::SystemEvent>(message)) {
    return 12;
  }
  return 35;  // OrderReplace
}

}  // namespace

TEST_CASE("parse is the inverse of serialize") {
  rc::prop("parse(serialize(m)) == m", [] {
    const itch::Message message = *itch::test::message();
    RC_ASSERT(itch::parse(itch::serialize(message)) == std::optional{message});
  });
}

TEST_CASE("each message has the length of its type") {
  rc::prop("size(serialize(m)) == length(type(m))", [] {
    const itch::Message message = *itch::test::message();
    RC_ASSERT(itch::serialize(message).size() == expected_length(message));
  });
}

TEST_CASE("a message with a byte more or less does not parse") {
  rc::prop("parse(bytes +- 1) is nothing", [] {
    std::vector<std::uint8_t> bytes =
        itch::serialize(*itch::test::message());
    if (*rc::gen::arbitrary<bool>()) {
      bytes.push_back(0);
    } else {
      bytes.pop_back();
    }
    RC_ASSERT(!itch::parse(bytes).has_value());
  });
}

TEST_CASE("another type does not parse") {
  // A Stock Directory message: type R, 39 bytes.
  std::vector<std::uint8_t> stock_directory(39, 0);
  stock_directory[0] = 'R';
  REQUIRE_FALSE(itch::parse(stock_directory).has_value());
  REQUIRE_FALSE(itch::parse({}).has_value());
}

TEST_CASE("a System Event is S, the header and the event code") {
  const std::vector<std::uint8_t> bytes =
      itch::serialize(itch::SystemEvent{{0, 0, 7}, 'O'});
  REQUIRE(bytes == std::vector<std::uint8_t>{'S', 0, 0, 0, 0, 0, 0, 0, 0,
                                             0, 7, 'O'});
}

TEST_CASE("an Add Order has the fields of the specification, big-endian") {
  const itch::AddOrder add{{0x0102, 0x0304, 0x05060708090a},
                           0x1112131415161718,
                           itch::Side::sell,
                           0x21222324,
                           {'A', 'A', 'P', 'L', ' ', ' ', ' ', ' '},
                           0x31323334,
                           std::nullopt};
  const std::vector<std::uint8_t> expected{
      'A',  0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x11,
      0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 'S',  0x21, 0x22, 0x23, 0x24,
      'A',  'A',  'P',  'L',  ' ',  ' ',  ' ',  ' ',  0x31, 0x32, 0x33, 0x34};
  REQUIRE(itch::serialize(add) == expected);
}

TEST_CASE("an Order Replace has the fields of the specification") {
  const itch::OrderReplace replace{{1, 2, 3}, 10, 11, 100, 2500};
  const std::vector<std::uint8_t> bytes = itch::serialize(replace);
  REQUIRE(bytes.size() == 35);
  REQUIRE(bytes[0] == 'U');
  REQUIRE(bytes[18] == 10);  // the last byte of the original reference
  REQUIRE(bytes[26] == 11);  // the last byte of the new reference
  REQUIRE(bytes[30] == 100);
  REQUIRE(bytes[34] == 0xc4);  // 2500 = 0x09c4
}
