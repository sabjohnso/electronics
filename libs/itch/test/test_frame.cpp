#include "generators.hpp"

#include <itch/frame.hpp>
#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

TEST_CASE("the deframer gives back the frames for each split of the bytes") {
  rc::prop("deframe(chunks(frames(ms))) == ms", [] {
    const auto messages = *rc::gen::container<std::vector<itch::Message>>(
        itch::test::message());
    std::vector<std::uint8_t> stream;
    for (const itch::Message& message : messages) {
      const std::vector<std::uint8_t> frame = itch::frame(message);
      stream.insert(stream.end(), frame.begin(), frame.end());
    }
    itch::Deframer deframer;
    std::vector<itch::Message> received;
    std::size_t offset = 0;
    while (offset < stream.size()) {
      const auto chunk = *rc::gen::inRange<std::size_t>(1, 50);
      const std::size_t end = std::min(stream.size(), offset + chunk);
      for (const auto& payload : deframer.feed(
               std::span{stream}.subspan(offset, end - offset))) {
        received.push_back(*itch::parse(payload));
      }
      offset = end;
    }
    RC_ASSERT(received == messages);
  });
}

TEST_CASE("a frame is the 2-byte length, big-endian, and the message") {
  const itch::OrderDelete erase{{1, 2, 3}, 4};
  const std::vector<std::uint8_t> frame = itch::frame(erase);
  REQUIRE(frame.size() == 21);
  REQUIRE(frame[0] == 0);
  REQUIRE(frame[1] == 19);
  REQUIRE(frame[2] == 'D');
}

TEST_CASE("the deframer gives the frames of other types too") {
  const std::vector<std::uint8_t> stream{0, 3, 'S', 'x', 'y'};
  itch::Deframer deframer;
  const auto payloads = deframer.feed(stream);
  REQUIRE(payloads.size() == 1);
  REQUIRE(payloads[0] == std::vector<std::uint8_t>{'S', 'x', 'y'});
}
