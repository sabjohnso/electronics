#include <tfmini/command.hpp>
#include <tfmini/frame.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <span>
#include <vector>

namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint8_t kCommandHeader = 0x5A;

// Header, length (the whole frame), and trailing checksum all agree.
bool well_formed(const Bytes& frame) {
  return frame.size() >= 4 && frame.front() == kCommandHeader &&
         frame[1] == frame.size() &&
         frame.back() ==
             tfmini::checksum(std::span(frame).first(frame.size() - 1));
}

std::uint16_t rate_in(const Bytes& frame) {
  return static_cast<std::uint16_t>(frame[3] | (frame[4] << 8));
}

}  // namespace

// Expected bytes are the examples printed in the TFMini-S manual.

TEST_CASE("save settings command") {
  REQUIRE(tfmini::save_settings() == Bytes{0x5A, 0x04, 0x11, 0x6F});
}

TEST_CASE("restore factory settings command") {
  REQUIRE(tfmini::restore_factory_settings() ==
          Bytes{0x5A, 0x04, 0x10, 0x6E});
}

TEST_CASE("obtain firmware version command") {
  REQUIRE(tfmini::obtain_firmware_version() == Bytes{0x5A, 0x04, 0x01, 0x5F});
}

TEST_CASE("frame rate command") {
  REQUIRE(tfmini::set_frame_rate(100) ==
          Bytes{0x5A, 0x06, 0x03, 0x64, 0x00, 0xC7});
}

TEST_CASE("fixed commands are well formed") {
  for (const Bytes& frame :
       {tfmini::save_settings(), tfmini::restore_factory_settings(),
        tfmini::obtain_firmware_version()}) {
    REQUIRE(well_formed(frame));
  }
}

TEST_CASE("command properties") {
  rc::prop("every frame rate command is well formed and carries the rate",
           [] {
             const auto hz = *rc::gen::weightedOneOf<std::uint16_t>(
                 {{1, rc::gen::elementOf(std::vector<std::uint16_t>{
                          0, 1, 255, 256, 1000, 65535})},
                  {1, rc::gen::arbitrary<std::uint16_t>()}});
             const Bytes frame = tfmini::set_frame_rate(hz);
             RC_ASSERT(well_formed(frame));
             RC_ASSERT(frame[2] == 0x03);
             RC_ASSERT(rate_in(frame) == hz);
           });
}
