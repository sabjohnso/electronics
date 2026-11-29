#pragma once

// The serial protocol of projects/icesugar-cek.
//
// To the FPGA: the byte 'L', the number of words of the image (2 bytes,
// high byte first), then each word of the image, high byte first.  The
// FPGA ignores the bytes before an 'L', and a frame with more than
// max_image_words words.
//
// From the FPGA: one line for each run: the integer in decimal, the word
// "function", or "error: " and the reason, then "\r\n".

#include <cek/outcome.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace cek {

inline constexpr std::uint8_t load_command = 'L';

std::vector<std::uint8_t> frame(std::span<const std::uint16_t> image);

std::string reply_text(Outcome outcome);

// <line> can end with "\r\n" or not.  Nothing when it is not a reply.
std::optional<Outcome> parse_reply(std::string_view line);

}  // namespace cek
