#include <tfmini/stream_decoder.hpp>

#include "generators.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

namespace {

using tfmini_test::Bytes;
using tfmini_test::kHeader;
using Measurements = std::vector<tfmini::Measurement>;

void append(Bytes& to, const Bytes& more) {
  to.insert(to.end(), more.begin(), more.end());
}

Bytes concat(Bytes a, const Bytes& b) {
  append(a, b);
  return a;
}

Bytes frame_bytes(const tfmini::Measurement& m) {
  const tfmini::Frame frame = tfmini::encode(m);
  return Bytes(frame.begin(), frame.end());
}

Bytes frames_bytes(const Measurements& ms) {
  Bytes bytes;
  for (const auto& m : ms) {
    append(bytes, frame_bytes(m));
  }
  return bytes;
}

Measurements feed_fresh(const Bytes& bytes) {
  tfmini::StreamDecoder decoder;
  return decoder.feed(bytes);
}

// Reference decoder: try to decode a frame at every offset; after a frame,
// continue just past it. Simple and obviously correct, but it needs the
// whole input at once.
Measurements reference_decode(const Bytes& bytes) {
  Measurements out;
  std::size_t i = 0;
  while (i + tfmini::kFrameSize <= bytes.size()) {
    tfmini::Frame candidate{};
    std::copy_n(bytes.begin() + i, tfmini::kFrameSize, candidate.begin());
    if (const auto m = tfmini::decode(candidate)) {
      out.push_back(*m);
      i += tfmini::kFrameSize;
    } else {
      ++i;
    }
  }
  return out;
}

// One piece of a realistic noisy stream.
rc::Gen<Bytes> stream_piece() {
  const auto corrupted_frame = rc::gen::map(
      rc::gen::tuple(rc::gen::arbitrary<tfmini::Measurement>(),
                     rc::gen::inRange<std::size_t>(0, tfmini::kFrameSize),
                     rc::gen::inRange<int>(1, 256)),
      [](const auto& t) {
        const auto& [m, index, delta] = t;
        Bytes bytes = frame_bytes(m);
        bytes[index] = static_cast<std::uint8_t>(bytes[index] + delta);
        return bytes;
      });
  const auto valid_frame =
      rc::gen::map(rc::gen::arbitrary<tfmini::Measurement>(), frame_bytes);
  return rc::gen::oneOf(valid_frame, corrupted_frame,
                        tfmini_test::header_biased_bytes());
}

rc::Gen<Bytes> noisy_stream() {
  return rc::gen::map(rc::gen::container<std::vector<Bytes>>(stream_piece()),
                      [](const std::vector<Bytes>& pieces) {
                        Bytes bytes;
                        for (const auto& piece : pieces) {
                          append(bytes, piece);
                        }
                        return bytes;
                      });
}

// Bytes that can never start a frame, so they cannot hide a false one.
rc::Gen<Bytes> non_header_bytes() {
  return rc::gen::container<Bytes>(rc::gen::suchThat(
      rc::gen::arbitrary<std::uint8_t>(),
      [](std::uint8_t b) { return b != kHeader; }));
}

const tfmini::Measurement kExample{
    .distance = 500, .strength = 3000, .temperature_raw = 2320};

}  // namespace

TEST_CASE("a fresh decoder yields nothing for no bytes") {
  REQUIRE(feed_fresh({}).empty());
}

TEST_CASE("an incomplete frame yields nothing") {
  Bytes bytes = frame_bytes(kExample);
  bytes.pop_back();
  REQUIRE(feed_fresh(bytes).empty());
}

TEST_CASE("a lone header byte before a frame does not hide the frame") {
  REQUIRE(feed_fresh(concat({kHeader}, frame_bytes(kExample))) ==
          Measurements{kExample});
}

TEST_CASE("a corrupted frame is skipped and the next frame is decoded") {
  Bytes corrupted = frame_bytes(kExample);
  corrupted[4] ^= 0xFF;
  REQUIRE(feed_fresh(concat(corrupted, frame_bytes(kExample))) ==
          Measurements{kExample});
}

TEST_CASE("a frame that starts inside a failed window is still decoded") {
  // A truncated frame (header and three bytes) runs into a real frame, so
  // the first full window fails its checksum while the real frame begins
  // five bytes into it.
  Bytes truncated = frame_bytes(kExample);
  truncated.resize(5);
  REQUIRE(feed_fresh(concat(truncated, frame_bytes(kExample))) ==
          Measurements{kExample});
}

TEST_CASE("stream decoder properties") {
  rc::prop("output equals the reference decoder on noisy streams", [] {
    const Bytes input = *noisy_stream();
    RC_ASSERT(feed_fresh(input) == reference_decode(input));
  });

  rc::prop("back-to-back frames decode to their measurements in order",
           [](const Measurements& ms) {
             RC_ASSERT(feed_fresh(frames_bytes(ms)) == ms);
           });

  rc::prop("bytes that contain no header byte do not hide the next frame",
           [](const tfmini::Measurement& m) {
             const Bytes noise = *non_header_bytes();
             RC_ASSERT(feed_fresh(concat(noise, frame_bytes(m))) ==
                       Measurements{m});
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

             tfmini::StreamDecoder decoder;
             Measurements chunked;
             for (std::size_t k = 0; k + 1 < bounds.size(); ++k) {
               const auto chunk = std::span(input).subspan(
                   bounds[k], bounds[k + 1] - bounds[k]);
               const Measurements got = decoder.feed(chunk);
               chunked.insert(chunked.end(), got.begin(), got.end());
             }
             RC_ASSERT(chunked == feed_fresh(input));
           });
}
