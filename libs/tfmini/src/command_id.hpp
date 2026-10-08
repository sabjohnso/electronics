#pragma once

// Command identifiers, private to the tfmini component. A reply carries the
// identifier of the command it answers, so commands and replies share them.

#include <cstdint>

namespace tfmini::command_id {

constexpr std::uint8_t firmware_version = 0x01;
constexpr std::uint8_t frame_rate = 0x03;
constexpr std::uint8_t restore_factory_settings = 0x10;
constexpr std::uint8_t save_settings = 0x11;

}  // namespace tfmini::command_id
