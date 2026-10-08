#include <sensor_app/session.hpp>

#include <tfmini/command.hpp>
#include <tfmini/frame.hpp>
#include <tfmini/link_monitor.hpp>
#include <tfmini/reply.hpp>
#include <tfmini/stream_decoder.hpp>

#include "generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <span>
#include <utility>
#include <vector>

using namespace std::chrono_literals;
using std::chrono::microseconds;
using std::chrono::milliseconds;
using tfmini::LinkEvent;
using tfmini_test::Bytes;

namespace {

constexpr tfmini::BackoffPolicy kPolicy{
    .initial = 100ms, .factor = 2, .cap = 5000ms};
constexpr std::uint16_t kFrameRateHz = 10;
constexpr milliseconds kLinkTimeout = 1000ms;
constexpr milliseconds kReadTimeout = 100ms;
constexpr microseconds kByteTime = 87us;  // one byte at 115200 baud
constexpr std::size_t kMaxChunk = 64;     // Session's read buffer

const tfmini::FirmwareVersion kVersion{.major = 3, .minor = 0, .patch = 0};

Bytes version_reply() {
  return tfmini::encode(tfmini::Reply{
      .id = 0x01, .payload = {kVersion.patch, kVersion.minor, kVersion.major}});
}

Bytes frame_bytes(const tfmini::Measurement& m) {
  const tfmini::Frame f = tfmini::encode(m);
  return Bytes(f.begin(), f.end());
}

// A scripted sensor on a simulated clock. Each read takes the next scripted
// chunk; an empty slot (or an empty script) makes the read wait out its
// whole timeout and return nothing, as a blocking UART read does.
struct FakeSensor {
  microseconds now{0};
  std::deque<std::optional<Bytes>> incoming;
  std::vector<std::pair<microseconds, Bytes>> sent;  // time sent, bytes
  std::vector<milliseconds> read_timeouts;
  std::function<void(FakeSensor&, const Bytes&)> respond =
      [](FakeSensor&, const Bytes&) {};

  sensor_app::SensorPort port() {
    return {
        .send = [this](std::span<const std::uint8_t> frame) {
          sent.emplace_back(now, Bytes(frame.begin(), frame.end()));
          respond(*this, sent.back().second);
        },
        .read = [this](std::span<std::uint8_t> buffer, milliseconds timeout)
            -> std::span<const std::uint8_t> {
          read_timeouts.push_back(timeout);
          if (incoming.empty() || !incoming.front()) {
            if (!incoming.empty()) {
              incoming.pop_front();
            }
            now += timeout;
            return {};
          }
          const Bytes chunk = *incoming.front();
          incoming.pop_front();
          const std::size_t n = std::min(chunk.size(), buffer.size());
          std::copy_n(chunk.begin(), n, buffer.begin());
          if (n < chunk.size()) {
            incoming.emplace_front(Bytes(chunk.begin() + n, chunk.end()));
          }
          now += kByteTime * static_cast<long>(n);
          return buffer.first(n);
        }};
  }

  sensor_app::Clock clock() {
    return [this] { return now; };
  }

  std::vector<Bytes> sent_bytes() const {
    std::vector<Bytes> out;
    for (const auto& [time, bytes] : sent) {
      out.push_back(bytes);
    }
    return out;
  }
};

struct HandshakeRecord {
  std::vector<tfmini::FirmwareVersion> found;
  std::vector<std::pair<unsigned, milliseconds>> no_replies;

  sensor_app::HandshakeObserver observer() {
    return {.sensor_found = [this](const tfmini::FirmwareVersion& v) {
              found.push_back(v);
            },
            .no_reply = [this](unsigned attempt, milliseconds waited) {
              no_replies.emplace_back(attempt, waited);
            }};
  }
};

struct SessionRecord {
  std::vector<tfmini::Measurement> measurements;
  std::vector<LinkEvent> link_events;

  sensor_app::SessionObserver observer() {
    return {.measurement = [this](const tfmini::Measurement& m) {
              measurements.push_back(m);
            },
            .link_event = [this](LinkEvent e) { link_events.push_back(e); }};
  }
};

// A sensor that answers the version request only from the `n`th one on,
// and otherwise sends `noise` after each request.
std::function<void(FakeSensor&, const Bytes&)> answers_request(
    unsigned n, Bytes noise = {}) {
  return [n, noise, requests = 0u](FakeSensor& s, const Bytes& frame) mutable {
    if (frame != tfmini::obtain_firmware_version()) {
      return;
    }
    if (++requests >= n) {
      s.incoming.push_back(version_reply());
    } else if (!noise.empty()) {
      s.incoming.push_back(noise);
    }
  };
}

tfmini::FirmwareVersion connect(FakeSensor& sensor, HandshakeRecord& record) {
  return sensor_app::connect(sensor.port(), sensor.clock(), record.observer(),
                             kPolicy, kFrameRateHz);
}

// Bytes that are not a version reply: measurement frames, other replies,
// and noise with no header bytes. At least 12 bytes, so they take longer
// than 1 ms to arrive.
rc::Gen<Bytes> non_version_traffic() {
  const auto piece = rc::gen::oneOf(
      rc::gen::map(rc::gen::arbitrary<tfmini::Measurement>(), frame_bytes),
      rc::gen::map(rc::gen::inRange<std::uint8_t>(2, 0x20),
                   [](std::uint8_t id) {
                     return tfmini::encode(tfmini::Reply{.id = id, .payload = {}});
                   }),
      rc::gen::container<Bytes>(rc::gen::inRange<std::uint8_t>(0x60, 0xFF)));
  return rc::gen::suchThat(
      rc::gen::map(rc::gen::nonEmpty(rc::gen::container<std::vector<Bytes>>(piece)),
                   [](const std::vector<Bytes>& pieces) {
                     Bytes out;
                     for (const auto& p : pieces) {
                       out.insert(out.end(), p.begin(), p.end());
                     }
                     return out;
                   }),
      [](const Bytes& b) { return b.size() >= 12 && b.size() <= kMaxChunk; });
}

using Reads = std::vector<std::optional<Bytes>>;

// Noise biased toward header bytes, small enough for one read.
rc::Gen<Bytes> read_sized_noise() {
  return rc::gen::suchThat(tfmini_test::header_biased_bytes(),
                           [](const Bytes& b) {
                             return !b.empty() && b.size() <= kMaxChunk;
                           });
}

// `count` back-to-back frames cut into reads at arbitrary points, so frames
// straddle reads and the decoder must carry state from one poll to the next.
rc::Gen<Reads> split_frames(std::size_t count) {
  return rc::gen::mapcat(
      rc::gen::container<std::vector<tfmini::Measurement>>(
          count, rc::gen::arbitrary<tfmini::Measurement>()),
      [](const std::vector<tfmini::Measurement>& ms) {
        Bytes stream;
        for (const auto& m : ms) {
          const Bytes f = frame_bytes(m);
          stream.insert(stream.end(), f.begin(), f.end());
        }
        return rc::gen::map(
            rc::gen::container<std::vector<std::size_t>>(
                stream.size(), rc::gen::inRange<std::size_t>(1, 20)),
            [stream](const std::vector<std::size_t>& cuts) {
              Reads reads;
              std::size_t at = 0;
              for (const auto n : cuts) {
                if (at >= stream.size()) {
                  break;
                }
                const std::size_t end = std::min(stream.size(), at + n);
                reads.emplace_back(Bytes(stream.begin() + at, stream.begin() + end));
                at = end;
              }
              return reads;
            });
      });
}

// A run of 1 to 25 reads of one kind: silence, whole frames, frames split
// across reads, or noise interleaved with empty reads. Runs this long cross the link timeout, so
// silent, garbled, and recovered all occur.
rc::Gen<Reads> link_episode() {
  return rc::gen::mapcat(
      rc::gen::tuple(rc::gen::inRange(0, 4), rc::gen::inRange<std::size_t>(1, 26)),
      [](const auto& t) -> rc::Gen<Reads> {
        const auto& [kind, length] = t;
        switch (kind) {
          case 0:
            return rc::gen::just(Reads(length, std::nullopt));
          case 1:
            return rc::gen::container<Reads>(
                length,
                rc::gen::map(rc::gen::arbitrary<tfmini::Measurement>(),
                             [](const tfmini::Measurement& m) {
                               return std::optional{frame_bytes(m)};
                             }));
          case 2:
            return split_frames(length);
          default:
            return rc::gen::map(
                rc::gen::container<std::vector<Bytes>>(length,
                                                       read_sized_noise()),
                [](const std::vector<Bytes>& noise) {
                  Reads reads;
                  for (const auto& n : noise) {
                    reads.emplace_back(n);
                    reads.emplace_back(std::nullopt);
                  }
                  return reads;
                });
        }
      });
}

rc::Gen<Reads> link_episodes() {
  return rc::gen::map(rc::gen::container<std::vector<Reads>>(link_episode()),
                      [](const std::vector<Reads>& episodes) {
                        Reads all;
                        for (const auto& e : episodes) {
                          all.insert(all.end(), e.begin(), e.end());
                        }
                        return all;
                      });
}

}  // namespace

// Startup: find the sensor, then set its frame rate.

TEST_CASE("a sensor that answers at once is found and configured") {
  FakeSensor sensor;
  sensor.respond = answers_request(1);
  HandshakeRecord record;
  REQUIRE(connect(sensor, record) == kVersion);
  REQUIRE(record.found == std::vector{kVersion});
  REQUIRE(record.no_replies.empty());
  REQUIRE(sensor.sent_bytes() ==
          std::vector<Bytes>{tfmini::obtain_firmware_version(),
                             tfmini::set_frame_rate(kFrameRateHz)});
}

TEST_CASE("other replies and measurement frames do not hide the version") {
  FakeSensor sensor;
  sensor.respond = [](FakeSensor& s, const Bytes& frame) {
    if (frame != tfmini::obtain_firmware_version()) {
      return;
    }
    s.incoming.push_back(frame_bytes(
        {.distance = 24, .strength = 9000, .temperature_raw = 2400}));
    s.incoming.push_back(tfmini::set_frame_rate(10));  // an echoed command
    s.incoming.push_back(version_reply());
  };
  HandshakeRecord record;
  REQUIRE(connect(sensor, record) == kVersion);
  REQUIRE(record.no_replies.empty());
}

TEST_CASE("a version reply split into single bytes is still read") {
  FakeSensor sensor;
  sensor.respond = [](FakeSensor& s, const Bytes& frame) {
    if (frame == tfmini::obtain_firmware_version()) {
      for (const auto b : version_reply()) {
        s.incoming.push_back(Bytes{b});
      }
    }
  };
  HandshakeRecord record;
  REQUIRE(connect(sensor, record) == kVersion);
}

TEST_CASE("handshake properties") {
  rc::prop("a sensor that answers the nth request is found after n requests",
           [] {
             const auto answered_at = *rc::gen::inRange<unsigned>(1, 30);
             FakeSensor sensor;
             sensor.respond = answers_request(answered_at);
             HandshakeRecord record;
             RC_ASSERT(connect(sensor, record) == kVersion);

             std::vector<std::pair<unsigned, milliseconds>> expected;
             for (unsigned attempt = 0; attempt + 1 < answered_at; ++attempt) {
               expected.emplace_back(attempt + 1,
                                     tfmini::retry_delay(kPolicy, attempt));
             }
             RC_ASSERT(record.no_replies == expected);
             RC_ASSERT(record.found == std::vector{kVersion});

             std::vector<Bytes> requests(answered_at,
                                         tfmini::obtain_firmware_version());
             requests.push_back(tfmini::set_frame_rate(kFrameRateHz));
             RC_ASSERT(sensor.sent_bytes() == requests);
           });

  rc::prop("the sensor's version is reported before its frame rate is set",
           [] {
             const auto rate = *rc::gen::arbitrary<std::uint16_t>();
             const tfmini::FirmwareVersion version{
                 .major = *rc::gen::arbitrary<std::uint8_t>(),
                 .minor = *rc::gen::arbitrary<std::uint8_t>(),
                 .patch = *rc::gen::arbitrary<std::uint8_t>()};
             const auto answered_at = *rc::gen::inRange<unsigned>(1, 6);
             FakeSensor sensor;
             sensor.respond = [&, requests = 0u](FakeSensor& s,
                                                 const Bytes& frame) mutable {
               if (frame == tfmini::obtain_firmware_version() &&
                   ++requests >= answered_at) {
                 s.incoming.push_back(tfmini::encode(tfmini::Reply{
                     .id = 0x01,
                     .payload = {version.patch, version.minor, version.major}}));
               }
             };
             std::vector<std::size_t> sends_when_found;
             const sensor_app::HandshakeObserver observer{
                 .sensor_found = [&](const tfmini::FirmwareVersion& v) {
                   RC_ASSERT(v == version);
                   sends_when_found.push_back(sensor.sent.size());
                 }};
             RC_ASSERT(sensor_app::connect(sensor.port(), sensor.clock(),
                                           observer, kPolicy, rate) == version);
             RC_ASSERT(sends_when_found == std::vector<std::size_t>{answered_at});
             const std::vector<Bytes> sent = sensor.sent_bytes();
             RC_ASSERT(sent.back() == tfmini::set_frame_rate(rate));
             RC_ASSERT(std::count(sent.begin(), sent.end(),
                                  tfmini::set_frame_rate(rate)) == 1);
           });

  rc::prop("requests are spaced by their backoff windows, despite traffic",
           [] {
             const auto answered_at = *rc::gen::inRange<unsigned>(2, 12);
             FakeSensor sensor;
             sensor.respond =
                 answers_request(answered_at, *non_version_traffic());
             HandshakeRecord record;
             connect(sensor, record);

             for (unsigned attempt = 0; attempt + 1 < answered_at; ++attempt) {
               const auto spacing = sensor.sent[attempt + 1].first -
                                    sensor.sent[attempt].first;
               const auto window = tfmini::retry_delay(kPolicy, attempt);
               RC_ASSERT(spacing >= window);
               RC_ASSERT(spacing < window + 1ms);
             }
           });
}

// Running: decode measurements, report them, and supervise the link.

TEST_CASE("each measurement is reported once, in order") {
  const std::vector<tfmini::Measurement> sent{
      {.distance = 24, .strength = 9000, .temperature_raw = 2400},
      {.distance = 25, .strength = 9100, .temperature_raw = 2400}};
  FakeSensor sensor;
  for (const auto& m : sent) {
    sensor.incoming.push_back(frame_bytes(m));
  }
  SessionRecord record;
  sensor_app::Session session(sensor.port(), sensor.clock(), record.observer(),
                              kLinkTimeout, kReadTimeout);
  for (int i = 0; i < 3; ++i) {
    session.poll();
  }
  REQUIRE(record.measurements == sent);
  REQUIRE(record.link_events.empty());
  REQUIRE(sensor.read_timeouts == std::vector<milliseconds>(3, kReadTimeout));
}

TEST_CASE("a session measures silence from when it starts") {
  FakeSensor sensor;
  sensor.now = 7s;  // started long after boot
  SessionRecord record;
  sensor_app::Session session(sensor.port(), sensor.clock(), record.observer(),
                              kLinkTimeout, kReadTimeout);
  const auto reads_within_timeout = kLinkTimeout / kReadTimeout;
  for (long i = 0; i < reads_within_timeout; ++i) {
    session.poll();
  }
  REQUIRE(record.link_events.empty());
  session.poll();
  REQUIRE(record.link_events == std::vector{LinkEvent::silent});
}

TEST_CASE("session properties") {
  rc::prop("reports exactly what a link monitor fed the same reads reports",
           [] {
             const auto reads = *link_episodes();

             FakeSensor sensor;
             sensor.now = 3s;
             sensor.incoming.assign(reads.begin(), reads.end());
             SessionRecord record;
             sensor_app::Session session(sensor.port(), sensor.clock(),
                                         record.observer(), kLinkTimeout,
                                         kReadTimeout);
             for (std::size_t i = 0; i < reads.size(); ++i) {
               session.poll();
             }

             microseconds now = 3s;
             tfmini::StreamDecoder decoder;
             tfmini::LinkMonitor monitor(kLinkTimeout, now);
             SessionRecord expected;
             for (const auto& read : reads) {
               const Bytes bytes = read.value_or(Bytes{});
               now += read ? kByteTime * static_cast<long>(bytes.size())
                           : microseconds{kReadTimeout};
               const auto ms = decoder.feed(bytes);
               expected.measurements.insert(expected.measurements.end(),
                                            ms.begin(), ms.end());
               if (const auto e = monitor.observe(now, bytes.size(), ms.size())) {
                 expected.link_events.push_back(*e);
               }
             }
             RC_ASSERT(record.measurements == expected.measurements);
             RC_ASSERT(record.link_events == expected.link_events);
           });
}
