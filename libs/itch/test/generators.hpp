#pragma once

// RapidCheck generators for the ITCH messages of libs/itch.

#include <itch/message.hpp>

#include <rapidcheck.h>

#include <array>
#include <cstdint>
#include <optional>
#include <utility>

namespace itch::test {

inline rc::Gen<char> alphanumeric() {
  return rc::gen::oneOf(rc::gen::inRange('A', static_cast<char>('Z' + 1)),
                        rc::gen::inRange('0', static_cast<char>('9' + 1)),
                        rc::gen::just(' '));
}

template <std::size_t N>
rc::Gen<std::array<char, N>> text() {
  return rc::gen::container<std::array<char, N>>(alphanumeric());
}

// Nothing, or a value from <values>.
template <typename T>
rc::Gen<std::optional<T>> optional(rc::Gen<T> values) {
  return rc::gen::oneOf(
      rc::gen::just(std::optional<T>{}),
      rc::gen::map(std::move(values), [](T value) { return std::optional{value}; }));
}

inline rc::Gen<Header> header() {
  return rc::gen::build<Header>(
      rc::gen::set(&Header::locate),
      rc::gen::set(&Header::tracking),
      rc::gen::set(&Header::timestamp,
                   rc::gen::inRange<std::uint64_t>(0, std::uint64_t{1} << 48)));
}

inline rc::Gen<Side> side() { return rc::gen::element(Side::buy, Side::sell); }

inline rc::Gen<AddOrder> add_order() {
  return rc::gen::build<AddOrder>(
      rc::gen::set(&AddOrder::header, header()),
      rc::gen::set(&AddOrder::reference),
      rc::gen::set(&AddOrder::side, side()),
      rc::gen::set(&AddOrder::shares),
      rc::gen::set(&AddOrder::stock, text<8>()),
      rc::gen::set(&AddOrder::price),
      rc::gen::set(&AddOrder::attribution,
                   optional(text<4>())));
}

inline rc::Gen<OrderExecuted> order_executed() {
  return rc::gen::build<OrderExecuted>(
      rc::gen::set(&OrderExecuted::header, header()),
      rc::gen::set(&OrderExecuted::reference),
      rc::gen::set(&OrderExecuted::shares),
      rc::gen::set(&OrderExecuted::match),
      rc::gen::set(&OrderExecuted::with_price,
                   optional(rc::gen::build<ExecutionPrice>(
                       rc::gen::set(&ExecutionPrice::printable,
                                    rc::gen::element('Y', 'N')),
                       rc::gen::set(&ExecutionPrice::price)))));
}

inline rc::Gen<OrderCancel> order_cancel() {
  return rc::gen::build<OrderCancel>(
      rc::gen::set(&OrderCancel::header, header()),
      rc::gen::set(&OrderCancel::reference),
      rc::gen::set(&OrderCancel::shares));
}

inline rc::Gen<OrderDelete> order_delete() {
  return rc::gen::build<OrderDelete>(
      rc::gen::set(&OrderDelete::header, header()),
      rc::gen::set(&OrderDelete::reference));
}

inline rc::Gen<OrderReplace> order_replace() {
  return rc::gen::build<OrderReplace>(
      rc::gen::set(&OrderReplace::header, header()),
      rc::gen::set(&OrderReplace::original),
      rc::gen::set(&OrderReplace::reference),
      rc::gen::set(&OrderReplace::shares),
      rc::gen::set(&OrderReplace::price));
}

inline rc::Gen<SystemEvent> system_event() {
  return rc::gen::build<SystemEvent>(
      rc::gen::set(&SystemEvent::header, header()),
      rc::gen::set(&SystemEvent::code,
                   rc::gen::element('O', 'S', 'Q', 'M', 'E', 'C')));
}

inline rc::Gen<Message> message() {
  return rc::gen::oneOf(rc::gen::cast<Message>(system_event()),
                        rc::gen::cast<Message>(add_order()),
                        rc::gen::cast<Message>(order_executed()),
                        rc::gen::cast<Message>(order_cancel()),
                        rc::gen::cast<Message>(order_delete()),
                        rc::gen::cast<Message>(order_replace()));
}

}  // namespace itch::test
