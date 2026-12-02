#include "Vmessage_framer.h"
#include "generators.hpp"

#include <itch/frame.hpp>
#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// One byte of a frame at the output, with its marks.
struct Framed {
  std::uint8_t value;
  bool first;
  bool last;

  bool operator==(const Framed&) const = default;
};

// The framed bytes of <stream>, with <gap> idle cycles after each byte.
std::vector<Framed> run(const std::vector<std::uint8_t>& stream,
                        unsigned gap) {
  VerilatedContext context;
  Vmessage_framer framer{&context};
  std::vector<Framed> out;
  const auto tick = [&framer, &out] {
    framer.clk = 1;
    framer.eval();
    framer.clk = 0;
    framer.eval();
    if (framer.out_valid) {
      out.push_back({framer.out_byte, framer.out_first != 0,
                     framer.out_last != 0});
    }
  };
  framer.clk = 0;
  framer.in_valid = 0;
  framer.eval();
  for (std::uint8_t byte : stream) {
    framer.in_valid = 1;
    framer.in_byte = byte;
    tick();
    framer.in_valid = 0;
    for (unsigned idle = 0; idle < gap; ++idle) {
      tick();
    }
  }
  for (int idle = 0; idle < 4; ++idle) {
    tick();
  }
  return out;
}

}  // namespace

TEST_CASE("the framer marks the first and the last byte of each message") {
  rc::prop("framer(frames(ms)) == bytes of ms with marks", [] {
    const auto messages = *rc::gen::container<std::vector<itch::Message>>(
        itch::test::message());
    const auto gap = *rc::gen::inRange(0U, 4U);
    std::vector<std::uint8_t> stream;
    std::vector<Framed> expected;
    for (const itch::Message& message : messages) {
      const std::vector<std::uint8_t> frame = itch::frame(message);
      stream.insert(stream.end(), frame.begin(), frame.end());
      for (std::size_t i = 2; i < frame.size(); ++i) {
        expected.push_back({frame[i], i == 2, i + 1 == frame.size()});
      }
    }
    RC_ASSERT(run(stream, gap) == expected);
  });
}

TEST_CASE("a frame of length 0 gives no bytes") {
  const std::vector<std::uint8_t> stream{0, 0, 0, 1, 'D'};
  REQUIRE(run(stream, 0) == std::vector<Framed>{{'D', true, true}});
}
