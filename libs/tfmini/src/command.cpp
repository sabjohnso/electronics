#include <tfmini/command.hpp>
#include <tfmini/reply.hpp>

#include "command_id.hpp"

#include <initializer_list>

namespace tfmini {

namespace {

namespace id = command_id;

// Commands and replies share one wire format.
CommandFrame command_frame(std::uint8_t id,
                           std::initializer_list<std::uint8_t> payload) {
  return encode(Reply{.id = id, .payload = payload});
}

}  // namespace

CommandFrame obtain_firmware_version() {
  return command_frame(id::firmware_version, {});
}

CommandFrame set_frame_rate(std::uint16_t hz) {
  return command_frame(id::frame_rate, {static_cast<std::uint8_t>(hz & 0xFF),
                                        static_cast<std::uint8_t>(hz >> 8)});
}

CommandFrame save_settings() { return command_frame(id::save_settings, {}); }

CommandFrame restore_factory_settings() {
  return command_frame(id::restore_factory_settings, {});
}

}  // namespace tfmini
