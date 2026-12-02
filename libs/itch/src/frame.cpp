#include <itch/frame.hpp>

#include <cstddef>

namespace itch {

std::vector<std::uint8_t> frame(const Message& message) {
  const std::vector<std::uint8_t> payload = serialize(message);
  std::vector<std::uint8_t> bytes{static_cast<std::uint8_t>(payload.size() >> 8),
                                  static_cast<std::uint8_t>(payload.size())};
  bytes.insert(bytes.end(), payload.begin(), payload.end());
  return bytes;
}

std::vector<std::vector<std::uint8_t>> Deframer::feed(
    std::span<const std::uint8_t> bytes) {
  pending_.insert(pending_.end(), bytes.begin(), bytes.end());
  std::vector<std::vector<std::uint8_t>> payloads;
  std::size_t offset = 0;
  while (pending_.size() - offset >= 2) {
    const std::size_t length =
        (std::size_t{pending_[offset]} << 8) | pending_[offset + 1];
    if (pending_.size() - offset - 2 < length) {
      break;
    }
    const auto begin = pending_.begin() + static_cast<std::ptrdiff_t>(offset + 2);
    payloads.emplace_back(begin, begin + static_cast<std::ptrdiff_t>(length));
    offset += 2 + length;
  }
  pending_.erase(pending_.begin(),
                 pending_.begin() + static_cast<std::ptrdiff_t>(offset));
  return payloads;
}

}  // namespace itch
