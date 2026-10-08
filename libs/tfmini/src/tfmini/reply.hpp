#pragma once

// TFMini-S reply frames: what the sensor sends back after a command.
//
// Wire format, shared with commands: 0x5A Length ID Payload... Checksum,
// where Length counts every byte of the frame. Replies arrive mixed into
// the stream of measurement frames, so ReplyDecoder resynchronizes the same
// way StreamDecoder does.

#include <tfmini/frame.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace tfmini {

struct Reply {
  std::uint8_t id;
  std::vector<std::uint8_t> payload;

  friend bool operator==(const Reply&, const Reply&) = default;
};

// No documented reply is longer than 8 bytes. A larger limit tolerates
// unknown replies; a smaller one lets a false header byte in a measurement
// frame delay the decoder less.
inline constexpr std::size_t kMaxReplySize = 16;
inline constexpr std::size_t kReplyOverhead = 4;  // header, length, ID, checksum
inline constexpr std::size_t kMaxReplyPayload = kMaxReplySize - kReplyOverhead;

// Precondition: r.payload.size() <= kMaxReplyPayload.
std::vector<std::uint8_t> encode(const Reply& r);

class ReplyDecoder {
 public:
  // The replies completed by `bytes`, in arrival order.
  std::vector<Reply> feed(std::span<const std::uint8_t> bytes);

 private:
  void drain_into(std::vector<Reply>& replies);

  std::vector<std::uint8_t> window_;  // never longer than kMaxReplySize
};

struct FirmwareVersion {
  std::uint8_t major;
  std::uint8_t minor;
  std::uint8_t patch;

  friend bool operator==(const FirmwareVersion&,
                         const FirmwareVersion&) = default;
};

// The version carried by a reply to obtain_firmware_version(), or nothing
// if `r` is some other reply. Payload V1 V2 V3 means version V3.V2.V1.
std::optional<FirmwareVersion> firmware_version(const Reply& r);

}  // namespace tfmini
