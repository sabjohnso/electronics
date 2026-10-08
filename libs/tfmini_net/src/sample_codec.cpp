#include <tfmini_net/sample_codec.hpp>

#include <algorithm>

#include "wire.hpp"

namespace tfmini_net {

namespace {

constexpr std::array<std::uint8_t, 4> kMagic{'T', 'F', 'N', 'S'};

}  // namespace

SampleDatagram encode(const Sample& s) {
  SampleDatagram datagram{};
  wire::SpanWriter w(datagram);
  for (std::uint8_t b : kMagic) w.put(b);
  w.put(kProtocolVersion);
  w.put(s.session);
  w.put(s.sequence);
  w.put(s.device_time_us);
  w.put(s.utc_us);
  w.put(s.measurement.distance);
  w.put(s.measurement.strength);
  w.put(s.measurement.temperature_raw);
  return datagram;
}

std::optional<Sample> decode_sample(std::span<const std::uint8_t> datagram) {
  if (datagram.size() != kSampleBytes ||
      !std::equal(kMagic.begin(), kMagic.end(), datagram.begin())) {
    return std::nullopt;
  }
  wire::Reader r(datagram.subspan(kMagic.size()));
  if (r.get<std::uint8_t>() != kProtocolVersion) return std::nullopt;
  Sample s{};
  s.session = r.get<std::uint32_t>();
  s.sequence = r.get<std::uint32_t>();
  s.device_time_us = r.get<std::uint64_t>();
  s.utc_us = r.get<std::uint64_t>();
  s.measurement.distance = r.get<std::uint16_t>();
  s.measurement.strength = r.get<std::uint16_t>();
  s.measurement.temperature_raw = r.get<std::uint16_t>();
  return s;
}

}  // namespace tfmini_net
