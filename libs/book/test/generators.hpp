#pragma once

// A RapidCheck generator for message streams to the book: mostly valid
// messages about the live orders, and some messages with an unknown
// reference, a live reference in an Add Order, a price far from the others,
// a price that is not a whole cent, another stock locate, or a System Event
// (sometimes the start of messages).

#include <book/book.hpp>
#include <itch/message.hpp>

#include <rapidcheck.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace book::test {

// One step of a stream, before it becomes a message.  The generator
// shrinks the steps, and stream() gives the messages.
struct Step {
  std::uint8_t kind;       // which message, see stream()
  std::uint32_t pick;      // which live order
  bool buy;
  std::int16_t offset;     // ticks from the middle price
  std::uint32_t shares;
};

inline rc::Gen<Step> step() {
  return rc::gen::build<Step>(
      rc::gen::set(&Step::kind, rc::gen::inRange<std::uint8_t>(0, 14)),
      rc::gen::set(&Step::pick),
      rc::gen::set(&Step::buy),
      rc::gen::set(&Step::offset, rc::gen::inRange<std::int16_t>(-40, 41)),
      rc::gen::set(&Step::shares, rc::gen::inRange<std::uint32_t>(1, 1000)));
}

inline rc::Gen<std::vector<Step>> steps() {
  return rc::gen::container<std::vector<Step>>(step());
}

// The messages of <steps>, for the stock locate 1.  The middle price is
// $100.00 (1 000 000), and the prices are whole cents.
inline std::vector<itch::Message> stream(const std::vector<Step>& steps) {
  constexpr std::uint32_t middle = 1'000'000;
  constexpr std::uint32_t cent = 100;
  std::vector<itch::Message> messages;
  std::vector<std::uint64_t> live;  // the references that can be live
  std::uint64_t next_reference = 1;
  const itch::Header header{1, 0, 0};
  for (const Step& s : steps) {
    const std::uint32_t price = static_cast<std::uint32_t>(
        static_cast<std::int64_t>(middle) + s.offset * std::int64_t{cent});
    const itch::Side side = s.buy ? itch::Side::buy : itch::Side::sell;
    const std::uint64_t old =
        live.empty() ? 999'999 : live[s.pick % live.size()];
    switch (s.kind) {
      case 0:
      case 1:
      case 2:
      case 3:
        messages.push_back(itch::AddOrder{header, next_reference, side,
                                          s.shares, {}, price, {}});
        live.push_back(next_reference++);
        break;
      case 4:
        messages.push_back(itch::OrderExecuted{header, old, s.shares, 0, {}});
        break;
      case 5:
        messages.push_back(itch::OrderCancel{header, old, s.shares});
        break;
      case 6:
        messages.push_back(itch::OrderDelete{header, old});
        break;
      case 7:
        messages.push_back(itch::OrderReplace{header, old, next_reference,
                                              s.shares, price});
        live.push_back(next_reference++);
        break;
      case 8:  // an unknown reference
        messages.push_back(itch::OrderDelete{header, 123'456'789});
        break;
      case 9:  // a price far from the others
        messages.push_back(itch::AddOrder{header, next_reference++, side,
                                          s.shares, {}, price * 3, {}});
        break;
      case 10:  // another stock locate
        messages.push_back(itch::OrderDelete{{2, 0, 0}, old});
        break;
      case 11:  // a reference that can be live
        messages.push_back(
            itch::AddOrder{header, old, side, s.shares, {}, price, {}});
        break;
      case 12:  // a System Event, for all the stock locates
        messages.push_back(
            itch::SystemEvent{{0, 0, 0}, s.pick % 8 == 0 ? 'O' : 'Q'});
        break;
      default:  // a price that is not a whole cent
        messages.push_back(itch::AddOrder{header, next_reference++, side,
                                          s.shares, {}, price + 1, {}});
        break;
    }
  }
  return messages;
}

}  // namespace book::test

namespace book::test {

inline rc::Gen<Output> output() {
  return rc::gen::oneOf(
      rc::gen::cast<Output>(rc::gen::build<TopOfBook>(
          rc::gen::set(&TopOfBook::bid_price), rc::gen::set(&TopOfBook::bid_size),
          rc::gen::set(&TopOfBook::ask_price), rc::gen::set(&TopOfBook::ask_size))),
      rc::gen::cast<Output>(rc::gen::build<Error>(
          rc::gen::set(&Error::code,
                       rc::gen::element(ErrorCode::price_out_of_range,
                                        ErrorCode::book_full,
                                        ErrorCode::unknown_order,
                                        ErrorCode::duplicate_order)),
          rc::gen::set(&Error::reference))));
}

}  // namespace book::test
