#include <book/output.hpp>

#include <cstddef>

namespace book {

namespace {

constexpr std::size_t top_length = 17;
constexpr std::size_t error_length = 10;

void put(std::vector<std::uint8_t>& bytes, std::uint64_t value,
         std::size_t size) {
  for (std::size_t i = size; i > 0; --i) {
    bytes.push_back(static_cast<std::uint8_t>(value >> (8 * (i - 1))));
  }
}

std::uint64_t get(std::span<const std::uint8_t> bytes, std::size_t offset,
                  std::size_t size) {
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < size; ++i) {
    value = (value << 8) | bytes[offset + i];
  }
  return value;
}

std::vector<std::uint8_t> encode_one(const TopOfBook& top) {
  std::vector<std::uint8_t> bytes{'T'};
  put(bytes, top.bid_price, 4);
  put(bytes, top.bid_size, 4);
  put(bytes, top.ask_price, 4);
  put(bytes, top.ask_size, 4);
  return bytes;
}

std::vector<std::uint8_t> encode_one(const Error& error) {
  std::vector<std::uint8_t> bytes{'R', static_cast<std::uint8_t>(error.code)};
  put(bytes, error.reference, 8);
  return bytes;
}

Output decode_top(std::span<const std::uint8_t> bytes) {
  return TopOfBook{static_cast<std::uint32_t>(get(bytes, 1, 4)),
                   static_cast<std::uint32_t>(get(bytes, 5, 4)),
                   static_cast<std::uint32_t>(get(bytes, 9, 4)),
                   static_cast<std::uint32_t>(get(bytes, 13, 4))};
}

Output decode_error(std::span<const std::uint8_t> bytes) {
  return Error{static_cast<ErrorCode>(bytes[1]), get(bytes, 2, 8)};
}

}  // namespace

std::vector<std::uint8_t> encode(const Output& output) {
  return std::visit([](const auto& o) { return encode_one(o); }, output);
}

std::vector<Output> OutputDecoder::feed(std::span<const std::uint8_t> bytes) {
  pending_.insert(pending_.end(), bytes.begin(), bytes.end());
  std::vector<Output> outputs;
  std::size_t offset = 0;
  while (offset < pending_.size()) {
    const std::uint8_t type = pending_[offset];
    const std::size_t length = type == 'T'   ? top_length
                               : type == 'R' ? error_length
                                             : 1;
    if (pending_.size() - offset < length) {
      break;
    }
    const std::span<const std::uint8_t> message{pending_.data() + offset,
                                                length};
    if (type == 'T') {
      outputs.push_back(decode_top(message));
    } else if (type == 'R') {
      outputs.push_back(decode_error(message));
    }
    offset += length;
  }
  pending_.erase(pending_.begin(),
                 pending_.begin() + static_cast<std::ptrdiff_t>(offset));
  return outputs;
}

}  // namespace book
