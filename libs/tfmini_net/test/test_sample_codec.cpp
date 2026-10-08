#include <tfmini_net/sample_codec.hpp>

#include "net_generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;
}

TEST_CASE("every sample decodes to itself") {
  rc::prop("decode_sample(encode(s)) == s", [](const tfmini_net::Sample& s) {
    const auto datagram = tfmini_net::encode(s);
    RC_ASSERT(tfmini_net::decode_sample(datagram) == std::optional(s));
  });
}

TEST_CASE("a datagram of the wrong size is not a sample") {
  rc::prop("size must match", [](const tfmini_net::Sample& s, std::uint8_t extra) {
    const auto datagram = tfmini_net::encode(s);
    Bytes longer(datagram.begin(), datagram.end());
    longer.resize(longer.size() + 1 + extra % 8);
    Bytes shorter(datagram.begin(), datagram.end() - 1);
    RC_ASSERT(!tfmini_net::decode_sample(longer).has_value());
    RC_ASSERT(!tfmini_net::decode_sample(shorter).has_value());
  });
}

TEST_CASE("a datagram with another magic number or version is not a sample") {
  rc::prop("magic and version must match",
           [](const tfmini_net::Sample& s, std::uint8_t position, std::uint8_t flip) {
             RC_PRE(flip != 0);
             auto datagram = tfmini_net::encode(s);
             datagram[position % 5] ^= flip;  // 4 magic bytes, then the version
             RC_ASSERT(!tfmini_net::decode_sample(datagram).has_value());
           });
}

TEST_CASE("a sample datagram has a fixed little-endian layout") {
  const tfmini_net::Sample s{.session = 0x04030201,
                             .sequence = 0x08070605,
                             .device_time_us = 0x100F0E0D0C0B0A09,
                             .utc_us = 0x1817161514131211,
                             .measurement = {.distance = 0x1A19,
                                             .strength = 0x1C1B,
                                             .temperature_raw = 0x1E1D}};
  const Bytes expected{'T',  'F',  'N',  'S',  0x01, 0x01, 0x02, 0x03, 0x04,
                       0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D,
                       0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16,
                       0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E};
  const auto datagram = tfmini_net::encode(s);
  REQUIRE(Bytes(datagram.begin(), datagram.end()) == expected);
}

TEST_CASE("a datagram that decodes is exactly the encoding of its sample") {
  rc::prop("encode(decode(b)) == b", [](const Bytes& tail) {
    Bytes datagram{'T', 'F', 'N', 'S', tfmini_net::kProtocolVersion};
    datagram.insert(datagram.end(), tail.begin(), tail.end());
    datagram.resize(tfmini_net::kSampleBytes);
    const auto sample = tfmini_net::decode_sample(datagram);
    RC_ASSERT(sample.has_value());
    const auto again = tfmini_net::encode(*sample);
    RC_ASSERT(Bytes(again.begin(), again.end()) == datagram);
  });
}
