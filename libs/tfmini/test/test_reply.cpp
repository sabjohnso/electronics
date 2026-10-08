#include <tfmini/command.hpp>
#include <tfmini/reply.hpp>

#include "generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <span>
#include <vector>

namespace tfmini {

inline std::ostream& operator<<(std::ostream& os, const Reply& r) {
  os << "Reply{id=" << unsigned{r.id} << ", payload=[";
  for (const auto b : r.payload) {
    os << unsigned{b} << ' ';
  }
  return os << "]}";
}

}  // namespace tfmini

namespace rc {

template <>
struct Arbitrary<tfmini::Reply> {
  static Gen<tfmini::Reply> arbitrary() {
    return gen::build<tfmini::Reply>(
        gen::set(&tfmini::Reply::id),
        gen::set(&tfmini::Reply::payload,
                 gen::mapcat(gen::inRange<std::size_t>(
                                 0, tfmini::kMaxReplyPayload + 1),
                             [](std::size_t n) {
                               return gen::container<std::vector<std::uint8_t>>(
                                   n, gen::arbitrary<std::uint8_t>());
                             })));
  }
};

}  // namespace rc

namespace {

using tfmini_test::Bytes;
using Replies = std::vector<tfmini::Reply>;

constexpr std::uint8_t kReplyHeader = 0x5A;

void append(Bytes& to, const Bytes& more) {
  to.insert(to.end(), more.begin(), more.end());
}

Replies feed_fresh(const Bytes& bytes) {
  tfmini::ReplyDecoder decoder;
  return decoder.feed(bytes);
}

// Reference decoder: try to read a reply at every offset; after a reply,
// continue just past it.
Replies reference_decode(const Bytes& bytes) {
  Replies out;
  std::size_t i = 0;
  while (i + 1 < bytes.size()) {
    const std::size_t length = bytes[i + 1];
    const bool plausible = bytes[i] == kReplyHeader && length >= 4 &&
                           length <= tfmini::kMaxReplySize &&
                           i + length <= bytes.size();
    if (plausible) {
      const auto frame = std::span(bytes).subspan(i, length);
      if (frame.back() == tfmini::checksum(frame.first(length - 1))) {
        out.push_back(tfmini::Reply{
            .id = frame[2],
            .payload = Bytes(frame.begin() + 3, frame.end() - 1)});
        i += length;
        continue;
      }
    }
    ++i;
  }
  return out;
}

// Enough non-header bytes to complete any reply the input left unfinished,
// so the streaming decoder and the reference decoder see the same frames.
Bytes flushed(Bytes bytes) {
  bytes.insert(bytes.end(), tfmini::kMaxReplySize, 0x00);
  return bytes;
}

rc::Gen<Bytes> reply_bytes() {
  return rc::gen::map(rc::gen::arbitrary<tfmini::Reply>(),
                      [](const tfmini::Reply& r) { return tfmini::encode(r); });
}

rc::Gen<Bytes> measurement_bytes() {
  return rc::gen::map(rc::gen::arbitrary<tfmini::Measurement>(),
                      [](const tfmini::Measurement& m) {
                        const tfmini::Frame f = tfmini::encode(m);
                        return Bytes(f.begin(), f.end());
                      });
}

// Noise in which the reply header and small length bytes are common.
rc::Gen<Bytes> reply_biased_noise() {
  return rc::gen::container<Bytes>(rc::gen::weightedOneOf<std::uint8_t>(
      {{2, rc::gen::just(kReplyHeader)},
       {2, rc::gen::inRange<std::uint8_t>(4, 17)},
       {1, rc::gen::arbitrary<std::uint8_t>()}}));
}

// A realistic input: replies mixed into measurement frames and noise.
rc::Gen<Bytes> noisy_stream() {
  return rc::gen::map(
      rc::gen::container<std::vector<Bytes>>(rc::gen::oneOf(
          reply_bytes(), measurement_bytes(), reply_biased_noise())),
      [](const std::vector<Bytes>& pieces) {
        Bytes bytes;
        for (const auto& piece : pieces) {
          append(bytes, piece);
        }
        return bytes;
      });
}

// Replies shaped like a version reply, and near misses that differ in the
// ID or the payload length, so both answers of firmware_version occur.
rc::Gen<tfmini::Reply> version_like_replies() {
  const auto payload_of = [](std::size_t n) {
    return rc::gen::container<std::vector<std::uint8_t>>(
        n, rc::gen::arbitrary<std::uint8_t>());
  };
  return rc::gen::oneOf(
      rc::gen::map(payload_of(3),
                   [](Bytes p) { return tfmini::Reply{.id = 0x01, .payload = p}; }),
      rc::gen::map(rc::gen::tuple(rc::gen::arbitrary<std::uint8_t>(),
                                  payload_of(3)),
                   [](const auto& t) {
                     const auto& [id, p] = t;
                     return tfmini::Reply{.id = id, .payload = p};
                   }),
      rc::gen::map(rc::gen::mapcat(rc::gen::elementOf(std::vector<std::size_t>{0, 1, 2, 4}),
                                   payload_of),
                   [](Bytes p) { return tfmini::Reply{.id = 0x01, .payload = p}; }));
}

const tfmini::Reply kVersionReply{.id = 0x01, .payload = {0x03, 0x01, 0x02}};

}  // namespace

// Wire format, shared with commands: 5A Length ID Payload... Checksum.

TEST_CASE("encode writes the command wire format") {
  REQUIRE(tfmini::encode(kVersionReply) ==
          Bytes{0x5A, 0x07, 0x01, 0x03, 0x01, 0x02, 0x68});
}

TEST_CASE("a reply after a measurement frame is decoded") {
  const tfmini::Frame m = tfmini::encode(
      tfmini::Measurement{.distance = 24, .strength = 12000,
                          .temperature_raw = 2384});
  Bytes bytes(m.begin(), m.end());
  append(bytes, tfmini::encode(kVersionReply));
  REQUIRE(feed_fresh(bytes) == Replies{kVersionReply});
}

TEST_CASE("a reply that starts inside a false reply is still decoded") {
  // 5A 08 looks like the start of an 8-byte reply; the real reply begins
  // two bytes later, inside that false frame.
  Bytes bytes{0x5A, 0x08};
  append(bytes, tfmini::encode(kVersionReply));
  REQUIRE(feed_fresh(flushed(bytes)) == Replies{kVersionReply});
}

TEST_CASE("a length byte outside 4..kMaxReplySize is not a reply") {
  REQUIRE(feed_fresh(flushed({0x5A, 0x03, 0x5D})).empty());
}

// Firmware version reply: 5A 07 01 V1 V2 V3 Checksum, version V3.V2.V1.

TEST_CASE("firmware_version reads the version reply") {
  REQUIRE(tfmini::firmware_version(kVersionReply) ==
          tfmini::FirmwareVersion{.major = 2, .minor = 1, .patch = 3});
}

TEST_CASE("firmware_version accepts the reply to obtain_firmware_version") {
  const auto request = tfmini::obtain_firmware_version();
  const tfmini::Reply reply{.id = request[2], .payload = {0x03, 0x01, 0x02}};
  REQUIRE(tfmini::firmware_version(reply).has_value());
}

TEST_CASE("firmware_version rejects other replies") {
  REQUIRE_FALSE(
      tfmini::firmware_version({.id = 0x03, .payload = {0x03, 0x01, 0x02}}));
  REQUIRE_FALSE(tfmini::firmware_version({.id = 0x01, .payload = {0x03}}));
}

TEST_CASE("reply decoder properties") {
  rc::prop("decoding an encoded reply gives the reply back",
           [](const tfmini::Reply& r) {
             RC_ASSERT(feed_fresh(tfmini::encode(r)) == Replies{r});
           });

  rc::prop("output equals the reference decoder on noisy streams", [] {
    const Bytes input = flushed(*noisy_stream());
    RC_ASSERT(feed_fresh(input) == reference_decode(input));
  });

  rc::prop("cutting the input into chunks of any sizes does not change the "
           "output",
           [] {
             const Bytes input = *noisy_stream();
             const auto cuts = *rc::gen::container<std::vector<std::size_t>>(
                 rc::gen::inRange<std::size_t>(0, input.size() + 1));
             std::vector<std::size_t> bounds = cuts;
             bounds.push_back(0);
             bounds.push_back(input.size());
             std::sort(bounds.begin(), bounds.end());

             tfmini::ReplyDecoder decoder;
             Replies chunked;
             for (std::size_t k = 0; k + 1 < bounds.size(); ++k) {
               const auto got = decoder.feed(std::span(input).subspan(
                   bounds[k], bounds[k + 1] - bounds[k]));
               chunked.insert(chunked.end(), got.begin(), got.end());
             }
             RC_ASSERT(chunked == feed_fresh(input));
           });

  rc::prop("replies sent back to back decode in order",
           [](const std::vector<tfmini::Reply>& replies) {
             Bytes bytes;
             for (const auto& r : replies) {
               append(bytes, tfmini::encode(r));
             }
             RC_ASSERT(feed_fresh(bytes) == replies);
           });

  rc::prop("every command frame decodes as a reply with its ID", [] {
    const auto hz = *rc::gen::arbitrary<std::uint16_t>();
    for (const Bytes& command :
         {tfmini::obtain_firmware_version(), tfmini::save_settings(),
          tfmini::restore_factory_settings(), tfmini::set_frame_rate(hz)}) {
      const Replies decoded = feed_fresh(command);
      RC_ASSERT(decoded.size() == 1u);
      RC_ASSERT(decoded.front().id == command[2]);
    }
  });

  rc::prop("firmware_version accepts exactly ID 1 with three payload bytes",
           [] {
             const tfmini::Reply r = *version_like_replies();
             RC_CLASSIFY(tfmini::firmware_version(r).has_value(), "version");
             const auto version = tfmini::firmware_version(r);
             RC_ASSERT(version.has_value() ==
                       (r.id == 0x01 && r.payload.size() == 3));
             if (version) {
               RC_ASSERT(version->major == r.payload[2]);
               RC_ASSERT(version->minor == r.payload[1]);
               RC_ASSERT(version->patch == r.payload[0]);
             }
           });
}
