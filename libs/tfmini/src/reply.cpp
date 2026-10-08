#include <tfmini/reply.hpp>

#include "command_id.hpp"

namespace tfmini {

namespace {

constexpr std::uint8_t kReplyHeader = 0x5A;

constexpr std::size_t kFirmwareVersionPayload = 3;

// Whether `bytes` could be the first bytes of a reply, judged by the header
// and the length byte.
bool could_start_reply(std::span<const std::uint8_t> bytes) {
  if (bytes.empty()) {
    return true;
  }
  if (bytes[0] != kReplyHeader) {
    return false;
  }
  return bytes.size() < 2 ||
         (bytes[1] >= kReplyOverhead && bytes[1] <= kMaxReplySize);
}

bool checksum_matches(std::span<const std::uint8_t> frame) {
  return frame.back() == checksum(frame.first(frame.size() - 1));
}

Reply reply_from(std::span<const std::uint8_t> frame) {
  return Reply{.id = frame[2],
               .payload = std::vector<std::uint8_t>(frame.begin() + 3,
                                                    frame.end() - 1)};
}

}  // namespace

std::vector<std::uint8_t> encode(const Reply& r) {
  std::vector<std::uint8_t> frame{
      kReplyHeader, static_cast<std::uint8_t>(kReplyOverhead + r.payload.size()),
      r.id};
  frame.insert(frame.end(), r.payload.begin(), r.payload.end());
  frame.push_back(checksum(frame));
  return frame;
}

std::vector<Reply> ReplyDecoder::feed(std::span<const std::uint8_t> bytes) {
  std::vector<Reply> replies;
  for (const std::uint8_t byte : bytes) {
    window_.push_back(byte);
    drain_into(replies);
  }
  return replies;
}

// Consume every complete reply at the front of the window. A full candidate
// that fails its checksum is not a reply, but a real one may start at a
// later byte inside it, so slide by one and look again.
void ReplyDecoder::drain_into(std::vector<Reply>& replies) {
  for (;;) {
    while (!could_start_reply(window_)) {
      window_.erase(window_.begin());
    }
    if (window_.size() < 2 || window_.size() < window_[1]) {
      return;
    }
    const auto frame = std::span(window_).first(window_[1]);
    if (checksum_matches(frame)) {
      replies.push_back(reply_from(frame));
      window_.erase(window_.begin(), window_.begin() + frame.size());
    } else {
      window_.erase(window_.begin());
    }
  }
}

std::optional<FirmwareVersion> firmware_version(const Reply& r) {
  if (r.id != command_id::firmware_version ||
      r.payload.size() != kFirmwareVersionPayload) {
    return std::nullopt;
  }
  return FirmwareVersion{
      .major = r.payload[2], .minor = r.payload[1], .patch = r.payload[0]};
}

}  // namespace tfmini
