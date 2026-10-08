#include <tfmini/reading.hpp>

#include "generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <limits>

namespace {

tfmini::Measurement with_strength(std::uint16_t strength) {
  return {.distance = 500, .strength = strength, .temperature_raw = 2320};
}

tfmini::Measurement with_temperature_raw(std::uint16_t raw) {
  return {.distance = 500, .strength = 3000, .temperature_raw = raw};
}

}  // namespace

// Datasheet: distance is unreliable when strength < 100 (too weak) or
// strength == 65535 (overexposed).

TEST_CASE("distance is unreliable when the signal is too weak") {
  REQUIRE_FALSE(tfmini::is_reliable(with_strength(0)));
  REQUIRE_FALSE(tfmini::is_reliable(with_strength(99)));
}

TEST_CASE("distance is reliable within the strength limits") {
  REQUIRE(tfmini::is_reliable(with_strength(100)));
  REQUIRE(tfmini::is_reliable(with_strength(65534)));
}

TEST_CASE("distance is unreliable when the receiver is overexposed") {
  REQUIRE_FALSE(tfmini::is_reliable(with_strength(65535)));
}

// Datasheet: degrees Celsius = raw / 8 - 256.

TEST_CASE("temperature converts the datasheet encoding") {
  REQUIRE(tfmini::temperature_celsius(with_temperature_raw(2320)) == 34.0f);
  REQUIRE(tfmini::temperature_celsius(with_temperature_raw(0)) == -256.0f);
  REQUIRE(tfmini::temperature_celsius(with_temperature_raw(2049)) ==
          0.125f);
}

TEST_CASE("reading properties") {
  rc::prop("distance is reliable exactly when 100 <= strength < 65535",
           [](std::uint16_t strength) {
             RC_ASSERT(tfmini::is_reliable(with_strength(strength)) ==
                       (strength >= 100 && strength < 65535));
           });

  rc::prop("temperature is raw / 8 - 256, exactly",
           [](std::uint16_t raw) {
             RC_ASSERT(tfmini::temperature_celsius(with_temperature_raw(raw)) ==
                       static_cast<float>(raw / 8.0 - 256.0));
           });

  rc::prop("reliability depends on strength alone",
           [](const tfmini::Measurement& a, const tfmini::Measurement& b) {
             tfmini::Measurement b_with_a_strength = b;
             b_with_a_strength.strength = a.strength;
             RC_ASSERT(tfmini::is_reliable(a) ==
                       tfmini::is_reliable(b_with_a_strength));
           });

  rc::prop("eight raw steps are exactly one degree",
           [](const tfmini::Measurement& m) {
             RC_PRE(m.temperature_raw <=
                    std::numeric_limits<std::uint16_t>::max() - 8);
             tfmini::Measurement warmer = m;
             warmer.temperature_raw += 8;
             RC_ASSERT(tfmini::temperature_celsius(warmer) -
                           tfmini::temperature_celsius(m) ==
                       1.0f);
           });

  rc::prop("temperature depends on the raw temperature alone",
           [](const tfmini::Measurement& a, const tfmini::Measurement& b) {
             tfmini::Measurement b_with_a_temperature = b;
             b_with_a_temperature.temperature_raw = a.temperature_raw;
             RC_ASSERT(tfmini::temperature_celsius(a) ==
                       tfmini::temperature_celsius(b_with_a_temperature));
           });
}
