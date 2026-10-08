#pragma once

// RapidCheck generators and printers for tfmini types, shared by all tests.

#include <tfmini/frame.hpp>

#include <rapidcheck.h>

#include <cstdint>
#include <ostream>
#include <vector>

namespace tfmini {

inline std::ostream& operator<<(std::ostream& os, const Measurement& m) {
  return os << "Measurement{distance=" << m.distance
            << ", strength=" << m.strength
            << ", temperature_raw=" << m.temperature_raw << "}";
}

}  // namespace tfmini

namespace tfmini_test {

using Bytes = std::vector<std::uint8_t>;

inline constexpr std::uint8_t kHeader = 0x59;

// A 16-bit field that often takes a value the code treats specially: the
// strength thresholds, the extremes, and values whose bytes look like a frame
// header.
inline rc::Gen<std::uint16_t> interesting_u16() {
  return rc::gen::weightedOneOf<std::uint16_t>(
      {{1, rc::gen::elementOf(std::vector<std::uint16_t>{
               0, 1, 99, 100, 0x59, 0x5900, 0x5959, 0xFF, 0x100, 65534,
               65535})},
       {2, rc::gen::arbitrary<std::uint16_t>()}});
}

// Noise in which header bytes are common, so false frame starts are common.
inline rc::Gen<Bytes> header_biased_bytes() {
  return rc::gen::container<Bytes>(rc::gen::weightedOneOf<std::uint8_t>(
      {{1, rc::gen::just(kHeader)},
       {1, rc::gen::arbitrary<std::uint8_t>()}}));
}

}  // namespace tfmini_test

namespace rc {

template <>
struct Arbitrary<tfmini::Measurement> {
  static Gen<tfmini::Measurement> arbitrary() {
    return gen::build<tfmini::Measurement>(
        gen::set(&tfmini::Measurement::distance,
                 tfmini_test::interesting_u16()),
        gen::set(&tfmini::Measurement::strength,
                 tfmini_test::interesting_u16()),
        gen::set(&tfmini::Measurement::temperature_raw,
                 tfmini_test::interesting_u16()));
  }
};

}  // namespace rc
