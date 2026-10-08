#include <tfmini/describe.hpp>

#include <tfmini/reading.hpp>

#include "generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

// The text the tfmini-s console prints and network clients print, so both
// read the same way.

using namespace std::chrono_literals;

TEST_CASE("a reliable measurement reads as distance, strength and chip temperature") {
  const tfmini::Measurement m{.distance = 269, .strength = 5150, .temperature_raw = 2568};
  REQUIRE(tfmini::describe(m) == "distance 269 cm  strength 5150  chip 65.0 C");
}

TEST_CASE("an unreliable measurement reads without its distance") {
  const tfmini::Measurement m{.distance = 269, .strength = 5, .temperature_raw = 2568};
  REQUIRE(tfmini::describe(m) == "distance unreliable  strength 5  chip 65.0 C");
}

TEST_CASE("the numbers in a measurement's text read back as the measurement") {
  rc::prop("parse(describe(m)) == m", [](tfmini::Measurement m) {
    const std::string text = tfmini::describe(m);
    unsigned distance = 0;
    unsigned strength = 0;
    float celsius = 0;
    if (tfmini::is_reliable(m)) {
      RC_ASSERT(std::sscanf(text.c_str(), "distance %u cm  strength %u  chip %f C", &distance,
                            &strength, &celsius) == 3);
      RC_ASSERT(distance == m.distance);
    } else {
      RC_ASSERT(std::sscanf(text.c_str(), "distance unreliable  strength %u  chip %f C",
                            &strength, &celsius) == 2);
    }
    RC_ASSERT(strength == m.strength);
    // One decimal place rounds by at most 0.05; float adds a little more.
    RC_ASSERT(std::abs(celsius - tfmini::temperature_celsius(m)) <= 0.0501f);
  });
}

TEST_CASE("a measurement shows its distance exactly when it is reliable") {
  rc::prop("distance shown iff reliable", [](tfmini::Measurement m) {
    const std::string shown = "distance " + std::to_string(m.distance) + " cm";
    RC_ASSERT(tfmini::describe(m).starts_with(shown) == tfmini::is_reliable(m));
  });
}

TEST_CASE("the firmware version reads as major.minor.patch") {
  REQUIRE(tfmini::describe(tfmini::FirmwareVersion{.major = 3, .minor = 0, .patch = 7}) ==
          "TFMini-S firmware 3.0.7");
}

TEST_CASE("link events read as their cause and remedy") {
  REQUIRE(tfmini::describe(tfmini::LinkEvent::silent, 1000ms) ==
          "no data from sensor for over 1000 ms; check wiring and power");
  REQUIRE(tfmini::describe(tfmini::LinkEvent::garbled, 1000ms) ==
          "bytes but no valid frame from sensor for over 1000 ms; check baud rate");
  REQUIRE(tfmini::describe(tfmini::LinkEvent::recovered, 1000ms) ==
          "sensor data restored");
}

TEST_CASE("every firmware version reads as major.minor.patch") {
  rc::prop("version text", [](std::uint8_t major, std::uint8_t minor, std::uint8_t patch) {
    RC_ASSERT(tfmini::describe(tfmini::FirmwareVersion{.major = major, .minor = minor,
                                                       .patch = patch}) ==
              "TFMini-S firmware " + std::to_string(major) + "." + std::to_string(minor) + "." +
                  std::to_string(patch));
  });
}

TEST_CASE("a fault's text names the timeout in full, and recovery ignores it") {
  rc::prop("timeout shown", [](std::int64_t timeout) {
    const std::chrono::milliseconds t{timeout};
    const std::string shown = "for over " + std::to_string(timeout) + " ms; check ";
    const std::string silent = tfmini::describe(tfmini::LinkEvent::silent, t);
    const std::string garbled = tfmini::describe(tfmini::LinkEvent::garbled, t);
    RC_ASSERT(silent.find(shown) != std::string::npos);
    RC_ASSERT(silent.ends_with("wiring and power"));
    RC_ASSERT(garbled.find(shown) != std::string::npos);
    RC_ASSERT(garbled.ends_with("baud rate"));
    RC_ASSERT(tfmini::describe(tfmini::LinkEvent::recovered, t) == "sensor data restored");
  });
}
