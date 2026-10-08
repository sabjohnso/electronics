#pragma once

// TFMini-S UART command frames, ready to write to the sensor.
//
// Wire format: 0x5A Length ID Payload... Checksum, where Length counts every
// byte of the frame. Each command is its own function, so adding a command
// adds a function and changes none of the existing ones.
//
// The output-format command is deliberately absent: switching the sensor to
// millimetres would change the meaning of Measurement::distance, which the
// decoder cannot see.

#include <cstdint>
#include <vector>

namespace tfmini {

using CommandFrame = std::vector<std::uint8_t>;

// The sensor answers with a reply frame; see reply.hpp.
CommandFrame obtain_firmware_version();

// Measurements per second. 0 stops continuous output (trigger mode); the
// manual lists 1-1000 Hz as the supported range. This function does not
// check the range; the sensor decides what to do with other values.
CommandFrame set_frame_rate(std::uint16_t hz);

// Settings changed by other commands are lost at power-off unless saved.
CommandFrame save_settings();

CommandFrame restore_factory_settings();

}  // namespace tfmini
