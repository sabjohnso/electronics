#include <tfmini_net/control_codec.hpp>

#include "net_generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

namespace {

using Bytes = std::vector<std::uint8_t>;
using Messages = std::vector<tfmini_net::ControlMessage>;

Bytes encode_all(const Messages& messages) {
  Bytes bytes;
  for (const auto& m : messages) {
    const Bytes one = tfmini_net::encode(m);
    bytes.insert(bytes.end(), one.begin(), one.end());
  }
  return bytes;
}

// Feeds `bytes` in pieces whose sizes come from `cuts`, collecting every
// message the decoder completes along the way.
Messages decode_in_pieces(const Bytes& bytes, const std::vector<std::size_t>& cuts) {
  tfmini_net::ControlDecoder decoder;
  Messages out;
  std::size_t at = 0;
  auto drain = [&] {
    while (auto m = decoder.next()) out.push_back(*m);
  };
  for (std::size_t cut : cuts) {
    const std::size_t n = std::min(cut, bytes.size() - at);
    decoder.feed(std::span(bytes).subspan(at, n));
    at += n;
    drain();
  }
  decoder.feed(std::span(bytes).subspan(at));
  drain();
  return out;
}

}  // namespace

TEST_CASE("a heartbeat is a length, a type and nothing else") {
  REQUIRE(tfmini_net::encode(tfmini_net::Heartbeat{}) == Bytes{0x01, 0x00, 0x04});
}

TEST_CASE("a hello carries the version and the UDP port, little-endian") {
  REQUIRE(tfmini_net::encode(tfmini_net::Hello{.version = 1, .udp_port = 0x1234}) ==
          Bytes{0x04, 0x00, 0x01, 0x01, 0x34, 0x12});
}

TEST_CASE("every control message decodes to itself") {
  rc::prop("decode(encode(m)) == m", [](const tfmini_net::ControlMessage& m) {
    tfmini_net::ControlDecoder decoder;
    decoder.feed(tfmini_net::encode(m));
    RC_ASSERT(decoder.next() == std::optional(m));
    RC_ASSERT(!decoder.next().has_value());
    RC_ASSERT(!decoder.failed());
  });
}

TEST_CASE("messages decode the same however the stream is split") {
  rc::prop("split stream", [](const Messages& messages,
                              const std::vector<std::uint8_t>& cuts) {
    const std::vector<std::size_t> sizes(cuts.begin(), cuts.end());
    RC_ASSERT(decode_in_pieces(encode_all(messages), sizes) == messages);
  });
}

TEST_CASE("an unknown message type fails the stream") {
  tfmini_net::ControlDecoder decoder;
  decoder.feed(Bytes{0x01, 0x00, 0x7F});
  REQUIRE_FALSE(decoder.next().has_value());
  REQUIRE(decoder.failed());
}

TEST_CASE("a payload of the wrong length fails the stream") {
  tfmini_net::ControlDecoder decoder;
  decoder.feed(Bytes{0x02, 0x00, 0x04, 0x00});  // heartbeat with one extra byte
  REQUIRE_FALSE(decoder.next().has_value());
  REQUIRE(decoder.failed());
}

TEST_CASE("an out-of-range enumeration fails the stream") {
  tfmini_net::ControlDecoder decoder;
  decoder.feed(Bytes{0x06, 0x00, 0x05, 0x09, 0xE8, 0x03, 0x00, 0x00});  // sensor status 9
  REQUIRE_FALSE(decoder.next().has_value());
  REQUIRE(decoder.failed());
}

TEST_CASE("a failed stream stays failed") {
  rc::prop("no message after failure", [](const tfmini_net::ControlMessage& m) {
    tfmini_net::ControlDecoder decoder;
    decoder.feed(Bytes{0x01, 0x00, 0x7F});
    decoder.feed(tfmini_net::encode(m));
    RC_ASSERT(!decoder.next().has_value());
    RC_ASSERT(decoder.failed());
  });
}

TEST_CASE("a strict prefix of a message is neither a message nor a failure") {
  rc::prop("prefix waits", [](const tfmini_net::ControlMessage& m, std::uint8_t cut) {
    const Bytes bytes = tfmini_net::encode(m);
    const std::size_t n = cut % bytes.size();
    tfmini_net::ControlDecoder decoder;
    decoder.feed(std::span(bytes).first(n));
    RC_ASSERT(!decoder.next().has_value());
    RC_ASSERT(!decoder.failed());
  });
}

TEST_CASE("a length longer than any message fails the stream at once") {
  rc::prop("oversized length", [] {
    const auto length = *rc::gen::inRange<std::uint32_t>(tfmini_net::kMaxMessageBytes + 1, 65536);
    tfmini_net::ControlDecoder decoder;
    decoder.feed(Bytes{static_cast<std::uint8_t>(length), static_cast<std::uint8_t>(length >> 8)});
    RC_ASSERT(!decoder.next().has_value());
    RC_ASSERT(decoder.failed());
  });
}

TEST_CASE("every message fits the length limit") {
  rc::prop("encoded size", [](const tfmini_net::ControlMessage& m) {
    RC_ASSERT(tfmini_net::encode(m).size() <= 2 + tfmini_net::kMaxMessageBytes);
  });
}

TEST_CASE("a welcome lays out session, timing and sensor firmware, little-endian") {
  using namespace std::chrono_literals;
  REQUIRE(tfmini_net::encode(tfmini_net::Welcome{.session = 0x04030201,
                                                 .heartbeat_interval = 1000ms,
                                                 .heartbeat_timeout = 3000ms,
                                                 .sensor = {.major = 3, .minor = 1, .patch = 2}}) ==
          Bytes{0x10, 0x00, 0x02, 0x01, 0x02, 0x03, 0x04, 0xE8, 0x03, 0x00, 0x00,
                0xB8, 0x0B, 0x00, 0x00, 0x03, 0x01, 0x02});
}

TEST_CASE("reject, sensor status and bye have fixed layouts") {
  using namespace std::chrono_literals;
  REQUIRE(tfmini_net::encode(tfmini_net::Reject{tfmini_net::RejectReason::server_full}) ==
          Bytes{0x02, 0x00, 0x03, 0x01});
  REQUIRE(tfmini_net::encode(tfmini_net::Reject{tfmini_net::RejectReason::unsupported_version}) ==
          Bytes{0x02, 0x00, 0x03, 0x02});
  REQUIRE(tfmini_net::encode(tfmini_net::SensorStatus{.event = tfmini::LinkEvent::garbled,
                                                      .link_timeout = 1000ms}) ==
          Bytes{0x06, 0x00, 0x05, 0x02, 0xE8, 0x03, 0x00, 0x00});
  REQUIRE(tfmini_net::encode(tfmini_net::Bye{}) == Bytes{0x01, 0x00, 0x06});
}

TEST_CASE("a declared length of exactly the limit waits for its bytes") {
  tfmini_net::ControlDecoder decoder;
  decoder.feed(Bytes{static_cast<std::uint8_t>(tfmini_net::kMaxMessageBytes), 0x00});
  REQUIRE_FALSE(decoder.next().has_value());
  REQUIRE_FALSE(decoder.failed());
}

TEST_CASE("a declared length of zero fails the stream") {
  tfmini_net::ControlDecoder decoder;
  decoder.feed(Bytes{0x00, 0x00});
  REQUIRE_FALSE(decoder.next().has_value());
  REQUIRE(decoder.failed());
}
