#pragma once

// RapidCheck generators and printers for tfmini_net types.

#include <tfmini_net/messages.hpp>

#include "generators.hpp"

#include <rapidcheck.h>

#include <ostream>

namespace tfmini_net {

inline std::ostream& operator<<(std::ostream& os, const Sample& s) {
  return os << "Sample{session=" << s.session << ", sequence=" << s.sequence
            << ", device_time_us=" << s.device_time_us
            << ", utc_us=" << s.utc_us << ", " << s.measurement << "}";
}

}  // namespace tfmini_net

namespace rc {

template <>
struct Arbitrary<tfmini::FirmwareVersion> {
  static Gen<tfmini::FirmwareVersion> arbitrary() {
    return gen::build<tfmini::FirmwareVersion>(
        gen::set(&tfmini::FirmwareVersion::major),
        gen::set(&tfmini::FirmwareVersion::minor),
        gen::set(&tfmini::FirmwareVersion::patch));
  }
};

template <>
struct Arbitrary<tfmini_net::Sample> {
  static Gen<tfmini_net::Sample> arbitrary() {
    return gen::build<tfmini_net::Sample>(
        gen::set(&tfmini_net::Sample::session),
        gen::set(&tfmini_net::Sample::sequence),
        gen::set(&tfmini_net::Sample::device_time_us),
        gen::set(&tfmini_net::Sample::utc_us),
        gen::set(&tfmini_net::Sample::measurement));
  }
};

template <>
struct Arbitrary<tfmini_net::ControlMessage> {
  static Gen<tfmini_net::ControlMessage> arbitrary() {
    using namespace tfmini_net;
    using Ms = std::chrono::milliseconds;
    const auto ms = gen::map(gen::arbitrary<std::uint32_t>(),
                             [](std::uint32_t n) { return Ms{n}; });
    return gen::oneOf(
        gen::map(gen::tuple(gen::arbitrary<std::uint8_t>(),
                            gen::arbitrary<std::uint16_t>()),
                 [](auto t) -> ControlMessage {
                   return Hello{.version = std::get<0>(t),
                                .udp_port = std::get<1>(t)};
                 }),
        gen::map(gen::tuple(gen::arbitrary<std::uint32_t>(), ms, ms,
                            gen::arbitrary<tfmini::FirmwareVersion>()),
                 [](auto t) -> ControlMessage {
                   return Welcome{.session = std::get<0>(t),
                                  .heartbeat_interval = std::get<1>(t),
                                  .heartbeat_timeout = std::get<2>(t),
                                  .sensor = std::get<3>(t)};
                 }),
        gen::map(gen::element(RejectReason::server_full,
                              RejectReason::unsupported_version),
                 [](RejectReason r) -> ControlMessage { return Reject{r}; }),
        gen::just<ControlMessage>(Heartbeat{}),
        gen::map(gen::tuple(gen::element(tfmini::LinkEvent::silent,
                                         tfmini::LinkEvent::garbled,
                                         tfmini::LinkEvent::recovered),
                            ms),
                 [](auto t) -> ControlMessage {
                   return SensorStatus{.event = std::get<0>(t),
                                       .link_timeout = std::get<1>(t)};
                 }),
        gen::just<ControlMessage>(Bye{}));
  }
};

}  // namespace rc
