#include "outcomes.hpp"

#include <cek/wire.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

TEST_CASE("a frame is L, the word count and the words, high byte first") {
  const std::vector<std::uint16_t> image{0x4003, 0x2000, 0x0007};
  const std::vector<std::uint8_t> expected{'L',  0x00, 0x03, 0x40, 0x03,
                                           0x20, 0x00, 0x00, 0x07};
  REQUIRE(cek::frame(image) == expected);
}

TEST_CASE("the reply of each outcome") {
  using cek::Outcome;
  using cek::Result;
  CHECK(cek::reply_text({Result::integer, 55}) == "55\r\n");
  CHECK(cek::reply_text({Result::integer, 0}) == "0\r\n");
  CHECK(cek::reply_text({Result::integer, 65535}) == "65535\r\n");
  CHECK(cek::reply_text({Result::function, 0}) == "function\r\n");
  CHECK(cek::reply_text({Result::unbound_variable, 0}) ==
        "error: unbound variable\r\n");
  CHECK(cek::reply_text({Result::not_a_function, 0}) ==
        "error: not a function\r\n");
  CHECK(cek::reply_text({Result::not_an_integer, 0}) ==
        "error: not an integer\r\n");
  CHECK(cek::reply_text({Result::heap_full, 0}) == "error: heap full\r\n");
  CHECK(cek::reply_text({Result::out_of_fuel, 0}) == "error: out of fuel\r\n");
  CHECK(cek::reply_text({Result::bad_term, 0}) == "error: bad term\r\n");
}

TEST_CASE("parse_reply is the inverse of reply_text") {
  rc::prop("parse_reply(reply_text(outcome)) == outcome", [] {
    const cek::Outcome outcome = *cek::test::outcome();
    const std::string text = cek::reply_text(outcome);
    RC_ASSERT(cek::parse_reply(text) == outcome);
    RC_ASSERT(cek::parse_reply(text.substr(0, text.size() - 2)) == outcome);
  });
}

TEST_CASE("parse_reply refuses a line that is not a reply") {
  for (const char* line : {"", "\r\n", "x", "65536", "-1", "12a", "error:",
                           "error: tired", "functions", " 5"}) {
    INFO(line);
    CHECK_FALSE(cek::parse_reply(line).has_value());
  }
}
