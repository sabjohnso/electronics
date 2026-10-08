#include "display.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <chrono>
#include <cstdint>
#include <ctime>
#include <string>
#include <vector>

using namespace std::chrono_literals;
using namespace tfmini_net;
using us = std::chrono::microseconds;
using Lines = std::vector<std::string>;

namespace {

// 2026-10-08T14:03:12.345Z
constexpr us kWhen{1'791'468'192'345'000};

Sample sample(std::uint64_t utc_us) {
  return {.session = 1,
          .sequence = 1234,
          .device_time_us = 12'345'678,
          .utc_us = utc_us,
          .measurement = {.distance = 269, .strength = 5150, .temperature_raw = 2568}};
}

}  // namespace

TEST_CASE("UTC time is shown to the millisecond in ISO 8601") {
  REQUIRE(display::utc(kWhen) == "2026-10-08T14:03:12.345Z");
}

TEST_CASE("the shown UTC time reads back as the time, rounded down to the millisecond") {
  rc::prop("parse(utc(t)) == floor(t)", [](std::uint32_t seconds, std::uint32_t micros) {
    const us t = std::chrono::seconds{seconds} + us{micros % 1'000'000};
    const std::string text = display::utc(t);
    std::tm parts{};
    int millis = -1;
    RC_ASSERT(std::sscanf(text.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d.%3dZ", &parts.tm_year,
                          &parts.tm_mon, &parts.tm_mday, &parts.tm_hour, &parts.tm_min,
                          &parts.tm_sec, &millis) == 7);
    parts.tm_year -= 1900;
    parts.tm_mon -= 1;
    const us back = std::chrono::seconds{timegm(&parts)} + std::chrono::milliseconds{millis};
    RC_ASSERT(back == std::chrono::floor<std::chrono::milliseconds>(t));
  });
}

TEST_CASE("a sample shows its server time, sequence number and measurement") {
  REQUIRE(display::lines(SampleArrived{sample(kWhen.count()), 0}, kWhen) ==
          Lines{"2026-10-08T14:03:12.345Z  seq 1234  distance 269 cm  strength 5150  chip 65.0 C"});
}

TEST_CASE("before the server's clock is set, a sample shows the server's uptime") {
  REQUIRE(display::lines(SampleArrived{sample(0), 0}, kWhen) ==
          Lines{"boot+12.346s  seq 1234  distance 269 cm  strength 5150  chip 65.0 C"});
}

TEST_CASE("missed samples are counted before the sample that follows them") {
  REQUIRE(display::lines(SampleArrived{sample(kWhen.count()), 3}, kWhen) ==
          Lines{"W 2026-10-08T14:03:12.345Z  missed 3 samples",
                "2026-10-08T14:03:12.345Z  seq 1234  distance 269 cm  strength 5150  chip 65.0 C"});
}

TEST_CASE("sensor faults read as on the sensor's own console") {
  REQUIRE(display::lines(StatusReport{tfmini::LinkEvent::silent, 1000ms}, kWhen) ==
          Lines{"E 2026-10-08T14:03:12.345Z  no data from sensor for over 1000 ms; check "
                "wiring and power"});
  REQUIRE(display::lines(StatusReport{tfmini::LinkEvent::recovered, 1000ms}, kWhen) ==
          Lines{"I 2026-10-08T14:03:12.345Z  sensor data restored"});
}

TEST_CASE("session changes are reported") {
  const Welcome welcome{.session = 77,
                        .heartbeat_interval = 1000ms,
                        .heartbeat_timeout = 3000ms,
                        .sensor = {.major = 3, .minor = 0, .patch = 0}};
  REQUIRE(display::lines(Joined{welcome}, kWhen) ==
          Lines{"I 2026-10-08T14:03:12.345Z  joined session 77; TFMini-S firmware 3.0.0"});
  REQUIRE(display::lines(Rejected{RejectReason::server_full}, kWhen) ==
          Lines{"E 2026-10-08T14:03:12.345Z  server rejected the session: server full"});
  REQUIRE(display::lines(Rejected{RejectReason::unsupported_version}, kWhen) ==
          Lines{"E 2026-10-08T14:03:12.345Z  server rejected the session: unsupported "
                "protocol version"});
  REQUIRE(display::lines(ServerLost{}, kWhen) ==
          Lines{"E 2026-10-08T14:03:12.345Z  lost the server"});
  REQUIRE(display::lines(ServerLeft{}, kWhen) ==
          Lines{"I 2026-10-08T14:03:12.345Z  server ended the session"});
  REQUIRE(display::lines(ProtocolError{}, kWhen) ==
          Lines{"E 2026-10-08T14:03:12.345Z  server sent a malformed message"});
}

TEST_CASE("one missed sample reads in the singular") {
  REQUIRE(display::lines(SampleArrived{sample(kWhen.count()), 1}, kWhen)[0] ==
          "W 2026-10-08T14:03:12.345Z  missed 1 sample");
}

TEST_CASE("a sample is one line, with a warning line first when samples were missed") {
  rc::prop("line count", [](std::uint32_t sequence, std::uint32_t missed, std::uint64_t utc) {
    Sample s = sample(utc % (1ull << 50));
    s.sequence = sequence;
    const Lines out = display::lines(SampleArrived{s, missed}, kWhen);
    RC_ASSERT(out.size() == (missed > 0 ? 2u : 1u));
    RC_ASSERT(out.back().find("  seq " + std::to_string(sequence) + "  ") != std::string::npos);
    if (missed > 0) RC_ASSERT(out.front().starts_with("W "));
  });
}

TEST_CASE("every other event is one line marked I or E") {
  rc::prop("one marked line", [](std::uint8_t which, std::int16_t timeout) {
    const ClientEvent events[] = {
        Joined{Welcome{}},
        Rejected{RejectReason::server_full},
        StatusReport{tfmini::LinkEvent::silent, std::chrono::milliseconds{timeout}},
        StatusReport{tfmini::LinkEvent::garbled, std::chrono::milliseconds{timeout}},
        StatusReport{tfmini::LinkEvent::recovered, std::chrono::milliseconds{timeout}},
        ServerLost{},
        ServerLeft{},
        ProtocolError{}};
    const ClientEvent& event = events[which % std::size(events)];
    const Lines out = display::lines(event, kWhen);
    RC_ASSERT(out.size() == 1u);
    RC_ASSERT(out[0].starts_with("I ") || out[0].starts_with("E "));
  });
}
