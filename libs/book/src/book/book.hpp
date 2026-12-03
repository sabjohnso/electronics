#pragma once

// The order book of one instrument, from the ITCH messages of libs/itch,
// and the reference for the gateware of icesugar-book.
//
// The book takes the messages of one stock locate and ignores the others.
// A System Event is for all the stock locates: the start of messages ('O')
// makes the book a new, empty book, and the other codes have no effect.
// It keeps the live orders and, for each side, a ladder of the total shares
// at each of <ladder> prices, <tick> price units apart.  The first price
// that the book accepts sets the base of the ladders: <ladder> / 2 ticks
// below that price, or 0.
//
// For each message, apply() gives the errors and then the new top of the
// book, if the top changed: the best bid price and size and the best ask
// price and size, with 0 for an empty side.  Thus a change below the best
// bid or above the best ask gives nothing.
//
// - Add Order adds an order.  A live reference gives duplicate_order, a
//   full book (<capacity> live orders) gives book_full, and a price that is
//   not on the ladder gives price_out_of_range.  The book does not add the
//   order then.
// - Order Executed and Order Cancel take shares from the order, and remove
//   it when no shares remain.  Order Delete removes it.  A reference that is
//   not live gives unknown_order.
// - Order Replace removes the original order and adds the new order on the
//   same side, with the errors of Add Order.

#include <itch/message.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <variant>
#include <vector>

namespace book {

struct Config {
  std::uint16_t locate = 1;
  std::uint32_t tick = 100;     // price units: $0.01
  std::uint32_t ladder = 8192;  // prices on each ladder
  std::size_t capacity = 3072;  // live orders
};

struct TopOfBook {
  std::uint32_t bid_price;
  std::uint32_t bid_size;
  std::uint32_t ask_price;
  std::uint32_t ask_size;

  friend bool operator==(const TopOfBook&, const TopOfBook&) = default;
};

enum class ErrorCode : std::uint8_t {
  price_out_of_range = 1,
  book_full = 2,
  unknown_order = 3,
  duplicate_order = 4,
};

struct Error {
  ErrorCode code;
  std::uint64_t reference;

  friend bool operator==(const Error&, const Error&) = default;
};

using Output = std::variant<TopOfBook, Error>;

class Book {
 public:
  explicit Book(Config config);

  std::vector<Output> apply(const itch::Message& message);

  TopOfBook top() const;

  // The total shares of the live orders of <side> at <price>.
  std::uint32_t level(itch::Side side, std::uint32_t price) const;

 private:
  struct Order {
    itch::Side side;
    std::size_t index;  // on the ladder of the side
    std::uint32_t shares;
  };

  // The prices of one side: the ladder and the index of the best level.
  struct Ladder {
    std::vector<std::uint32_t> sizes;
    std::optional<std::size_t> best;
  };

  void on(const itch::SystemEvent& event, std::vector<Output>& outputs);
  void on(const itch::AddOrder& add, std::vector<Output>& outputs);
  void on(const itch::OrderExecuted& executed, std::vector<Output>& outputs);
  void on(const itch::OrderCancel& cancel, std::vector<Output>& outputs);
  void on(const itch::OrderDelete& erase, std::vector<Output>& outputs);
  void on(const itch::OrderReplace& replace, std::vector<Output>& outputs);

  void add(std::uint64_t reference, itch::Side side, std::uint32_t price,
           std::uint32_t shares, std::vector<Output>& outputs);
  void reduce(std::uint64_t reference, std::uint32_t shares,
              std::vector<Output>& outputs);
  void remove(std::unordered_map<std::uint64_t, Order>::iterator order);
  bool concerns(const itch::Message& message) const;
  void clear();

  std::optional<std::size_t> index_of(std::uint32_t price);
  std::uint32_t price_of(std::size_t index) const;
  Ladder& ladder(itch::Side side);
  const Ladder& ladder(itch::Side side) const;
  void grow(itch::Side side, std::size_t index, std::uint32_t shares);
  void shrink(itch::Side side, std::size_t index, std::uint32_t shares);

  Config config_;
  std::unordered_map<std::uint64_t, Order> orders_;
  Ladder bids_;
  Ladder asks_;
  std::optional<std::uint64_t> base_ticks_;
};

}  // namespace book
