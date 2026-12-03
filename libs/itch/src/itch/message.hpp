#pragma once

// The messages of the order book in NASDAQ TotalView-ITCH 5.0, for one
// instrument: System Event (S), Add Order (A, and F with an attribution),
// Order Executed (E, and C with a price), Order Cancel (X), Order Delete (D)
// and Order Replace (U).  All the numbers are big-endian.  Each message starts with its type
// (1 byte), the stock locate (2), the tracking number (2) and the timestamp
// in nanoseconds since midnight (6).

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace itch {

enum class Side : std::uint8_t {
  buy,   // 'B'
  sell,  // 'S'
};

struct Header {
  std::uint16_t locate;
  std::uint16_t tracking;
  std::uint64_t timestamp;  // 48 bits

  friend bool operator==(const Header&, const Header&) = default;
};

// S (12 bytes): an event of the market, for example 'O' (start of
// messages) or 'C' (end of messages).
struct SystemEvent {
  Header header;
  char code;

  friend bool operator==(const SystemEvent&, const SystemEvent&) = default;
};

// A (36 bytes), or F (40 bytes) with an attribution.
struct AddOrder {
  Header header;
  std::uint64_t reference;
  Side side;
  std::uint32_t shares;
  std::array<char, 8> stock;
  std::uint32_t price;  // 4 decimal places
  std::optional<std::array<char, 4>> attribution;

  friend bool operator==(const AddOrder&, const AddOrder&) = default;
};

struct ExecutionPrice {
  char printable;  // 'Y' or 'N'
  std::uint32_t price;

  friend bool operator==(const ExecutionPrice&,
                         const ExecutionPrice&) = default;
};

// E (31 bytes), or C (36 bytes) with a price.
struct OrderExecuted {
  Header header;
  std::uint64_t reference;
  std::uint32_t shares;  // executed
  std::uint64_t match;
  std::optional<ExecutionPrice> with_price;

  friend bool operator==(const OrderExecuted&, const OrderExecuted&) = default;
};

// X (23 bytes).
struct OrderCancel {
  Header header;
  std::uint64_t reference;
  std::uint32_t shares;  // cancelled

  friend bool operator==(const OrderCancel&, const OrderCancel&) = default;
};

// D (19 bytes).
struct OrderDelete {
  Header header;
  std::uint64_t reference;

  friend bool operator==(const OrderDelete&, const OrderDelete&) = default;
};

// U (35 bytes): the order <original> becomes the order <reference>, on the
// same side, with new shares and a new price.
struct OrderReplace {
  Header header;
  std::uint64_t original;
  std::uint64_t reference;
  std::uint32_t shares;
  std::uint32_t price;

  friend bool operator==(const OrderReplace&, const OrderReplace&) = default;
};

using Message = std::variant<SystemEvent, AddOrder, OrderExecuted, OrderCancel,
                             OrderDelete, OrderReplace>;

std::vector<std::uint8_t> serialize(const Message& message);

// The message of <bytes>, or nothing for another type or a wrong length.
std::optional<Message> parse(std::span<const std::uint8_t> bytes);

}  // namespace itch
