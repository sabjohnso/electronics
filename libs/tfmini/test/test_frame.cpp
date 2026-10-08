#include <tfmini/frame.hpp>

#include "generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <array>
#include <cstdint>
#include <algorithm>
#include <numeric>
#include <span>
#include <vector>

// Checksum: the low byte of the sum of all bytes it covers.

TEST_CASE("checksum of no bytes is zero") {
  REQUIRE(tfmini::checksum({}) == 0);
}

TEST_CASE("checksum matches the datasheet save-settings command") {
  // 5A 04 11 6F: the last byte is the checksum of the first three.
  const std::array<std::uint8_t, 3> bytes{0x5A, 0x04, 0x11};
  REQUIRE(tfmini::checksum(bytes) == 0x6F);
}

TEST_CASE("checksum properties") {
  rc::prop("equals the sum of the bytes modulo 256",
           [](const std::vector<std::uint8_t>& bytes) {
             const unsigned sum =
                 std::accumulate(bytes.begin(), bytes.end(), 0u);
             RC_ASSERT(tfmini::checksum(bytes) == (sum & 0xFFu));
           });

  rc::prop("is additive over concatenation modulo 256",
           [](const std::vector<std::uint8_t>& a,
              const std::vector<std::uint8_t>& b) {
             std::vector<std::uint8_t> ab = a;
             ab.insert(ab.end(), b.begin(), b.end());
             RC_ASSERT(tfmini::checksum(ab) ==
                       static_cast<std::uint8_t>(tfmini::checksum(a) +
                                                 tfmini::checksum(b)));
           });
}

// Measurement frame: 59 59 Dist_L Dist_H Str_L Str_H Temp_L Temp_H Checksum.

namespace {

// Distance 500, strength 3000, raw temperature 2320.
constexpr tfmini::Frame kExampleFrame{0x59, 0x59, 0xF4, 0x01, 0xB8,
                                      0x0B, 0x10, 0x09, 0x83};
constexpr tfmini::Measurement kExampleMeasurement{
    .distance = 500, .strength = 3000, .temperature_raw = 2320};

}  // namespace

TEST_CASE("decode reads a well-formed frame") {
  REQUIRE(tfmini::decode(kExampleFrame) == kExampleMeasurement);
}

TEST_CASE("encode writes a well-formed frame") {
  REQUIRE(tfmini::encode(kExampleMeasurement) == kExampleFrame);
}

TEST_CASE("decode rejects a frame with a wrong header byte") {
  tfmini::Frame frame = kExampleFrame;
  frame[1] = 0x58;
  frame[8] = static_cast<std::uint8_t>(frame[8] - 1);  // keep checksum valid
  REQUIRE_FALSE(tfmini::decode(frame).has_value());
}

TEST_CASE("decode rejects a frame with a wrong checksum") {
  tfmini::Frame frame = kExampleFrame;
  frame[8] ^= 0x01;
  REQUIRE_FALSE(tfmini::decode(frame).has_value());
}

TEST_CASE("frame properties") {
  rc::prop("decode inverts encode", [](const tfmini::Measurement& m) {
    RC_ASSERT(tfmini::decode(tfmini::encode(m)) == m);
  });

  rc::prop("changing any one byte of a frame makes decode fail",
           [](const tfmini::Measurement& m) {
             const auto index = *rc::gen::inRange<std::size_t>(0, 9);
             const auto delta = *rc::gen::inRange<int>(1, 256);
             tfmini::Frame frame = tfmini::encode(m);
             frame[index] = static_cast<std::uint8_t>(frame[index] + delta);
             RC_ASSERT_FALSE(tfmini::decode(frame).has_value());
           });
}

TEST_CASE("decode accepts exactly the frames with a good header and checksum") {
  rc::prop("for 9 bytes biased toward headers", [] {
    const auto bytes = *rc::gen::container<std::vector<std::uint8_t>>(
        tfmini::kFrameSize,
        rc::gen::weightedOneOf<std::uint8_t>(
            {{1, rc::gen::just<std::uint8_t>(0x59)},
             {1, rc::gen::arbitrary<std::uint8_t>()}}));
    tfmini::Frame frame{};
    std::copy(bytes.begin(), bytes.end(), frame.begin());
    // Half the time, force a correct checksum so valid frames are common.
    if (*rc::gen::arbitrary<bool>()) {
      frame[8] = tfmini::checksum(std::span(frame).first(8));
    }
    const bool expected = frame[0] == 0x59 && frame[1] == 0x59 &&
                          frame[8] == tfmini::checksum(std::span(frame).first(8));
    const auto decoded = tfmini::decode(frame);
    RC_ASSERT(decoded.has_value() == expected);
    if (decoded) {
      RC_ASSERT(tfmini::encode(*decoded) == frame);
    }
  });
}

// could_start_frame: judged by the two header bytes alone.

TEST_CASE("could_start_frame examples") {
  using B = std::vector<std::uint8_t>;
  REQUIRE(tfmini::could_start_frame(B{}));
  REQUIRE(tfmini::could_start_frame(B{0x59}));
  REQUIRE(tfmini::could_start_frame(B{0x59, 0x59}));
  REQUIRE_FALSE(tfmini::could_start_frame(B{0x58}));
  REQUIRE_FALSE(tfmini::could_start_frame(B{0x59, 0x58}));
}

TEST_CASE("could_start_frame properties") {
  rc::prop("every prefix of an encoded frame could start a frame",
           [](const tfmini::Measurement& m) {
             const tfmini::Frame frame = tfmini::encode(m);
             const auto k = *rc::gen::inRange<std::size_t>(0, 10);
             RC_ASSERT(tfmini::could_start_frame(std::span(frame).first(k)));
           });

  rc::prop("is closed under taking prefixes", [] {
    const auto bytes = *rc::gen::container<std::vector<std::uint8_t>>(
        *rc::gen::inRange<std::size_t>(0, 10),
        rc::gen::weightedOneOf<std::uint8_t>(
            {{1, rc::gen::just<std::uint8_t>(0x59)},
             {1, rc::gen::arbitrary<std::uint8_t>()}}));
    const auto k = *rc::gen::inRange<std::size_t>(0, bytes.size() + 1);
    RC_PRE(tfmini::could_start_frame(bytes));
    RC_ASSERT(tfmini::could_start_frame(std::span(bytes).first(k)));
  });
}
