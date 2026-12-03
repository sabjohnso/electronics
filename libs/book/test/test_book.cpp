#include "generators.hpp"
#include "model.hpp"

#include <book/book.hpp>
#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

namespace {

const itch::Header header{1, 0, 0};

// The default book, and a small book whose ladder ends and capacity the
// generated streams reach.
const std::vector<book::Config> configs{book::Config{},
                                        book::Config{1, 100, 64, 12}};

itch::AddOrder add(std::uint64_t reference, itch::Side side,
                   std::uint32_t shares, std::uint32_t price) {
  return {header, reference, side, shares, {}, price, {}};
}

}  // namespace

TEST_CASE("the book gives the same outputs as the model") {
  rc::prop("apply(book, m) == apply(model, m) for each message", [] {
    const book::Config config = *rc::gen::elementOf(configs);
    const auto messages = book::test::stream(*book::test::steps());
    book::Book book{config};
    book::test::Model model{config};
    for (const itch::Message& message : messages) {
      RC_ASSERT(book.apply(message) == model.apply(message));
    }
  });
}

TEST_CASE("the book gives a top only when the top changes") {
  rc::prop("each top output differs from the top before", [] {
    const book::Config config = *rc::gen::elementOf(configs);
    const auto messages = book::test::stream(*book::test::steps());
    book::Book book{config};
    book::TopOfBook previous{};
    for (const itch::Message& message : messages) {
      for (const book::Output& output : book.apply(message)) {
        if (const auto* top = std::get_if<book::TopOfBook>(&output)) {
          RC_ASSERT(!(*top == previous));
          previous = *top;
        }
      }
      RC_ASSERT(book.top() == previous);
    }
  });
}

TEST_CASE("the size of each level is the sum of its live orders") {
  rc::prop("level(side, price) == sum of the live orders there", [] {
    const book::Config config = *rc::gen::elementOf(configs);
    const auto messages = book::test::stream(*book::test::steps());
    book::Book book{config};
    book::test::Model model{config};
    for (const itch::Message& message : messages) {
      book.apply(message);
      model.apply(message);
    }
    for (const auto& [reference, order] : model.orders()) {
      RC_ASSERT(book.level(order.side, order.price) ==
                model.level(order.side, order.price));
    }
  });
}

TEST_CASE("after the start of messages, the book is a new book") {
  rc::prop("apply(start; ms) == apply(new book; ms)", [] {
    const book::Config config = *rc::gen::elementOf(configs);
    const auto before = book::test::stream(*book::test::steps());
    const auto after = book::test::stream(*book::test::steps());
    book::Book book{config};
    for (const itch::Message& message : before) {
      book.apply(message);
    }
    book.apply(itch::SystemEvent{{0, 0, 0}, 'O'});
    RC_ASSERT(book.top() == book::TopOfBook{});
    book::Book fresh{config};
    for (const itch::Message& message : after) {
      RC_ASSERT(book.apply(message) == fresh.apply(message));
    }
  });
}

TEST_CASE("the start of messages gives an empty top, once") {
  book::Book book{book::Config{}};
  book.apply(add(1, itch::Side::buy, 10, 1'000'000));
  const itch::SystemEvent start{{0, 0, 0}, 'O'};
  REQUIRE(book.apply(start) ==
          std::vector<book::Output>{book::TopOfBook{}});
  REQUIRE(book.apply(start).empty());
  REQUIRE(book.apply(itch::SystemEvent{{0, 0, 0}, 'Q'}).empty());
}

TEST_CASE("an order below the best bid changes no top") {
  book::Book book{book::Config{}};
  const book::TopOfBook first{1'000'000, 100, 0, 0};
  REQUIRE(book.apply(add(1, itch::Side::buy, 100, 1'000'000)) ==
          std::vector<book::Output>{first});
  REQUIRE(book.apply(add(2, itch::Side::buy, 50, 999'900)).empty());
  const book::TopOfBook second{1'000'000, 100, 1'000'500, 200};
  REQUIRE(book.apply(add(3, itch::Side::sell, 200, 1'000'500)) ==
          std::vector<book::Output>{second});
  const book::TopOfBook after_trade{1'000'000, 60, 1'000'500, 200};
  REQUIRE(book.apply(itch::OrderExecuted{header, 1, 40, 0, {}}) ==
          std::vector<book::Output>{after_trade});
  const book::TopOfBook after_delete{999'900, 50, 1'000'500, 200};
  REQUIRE(book.apply(itch::OrderDelete{header, 1}) ==
          std::vector<book::Output>{after_delete});
}

TEST_CASE("a price off the ladder gives an error") {
  book::Book book{book::Config{}};
  book.apply(add(1, itch::Side::buy, 100, 1'000'000));
  // 4096 ticks of $0.01 above $100.00 is the first price off the ladder.
  REQUIRE(book.apply(add(2, itch::Side::sell, 100, 1'000'000 + 4096 * 100)) ==
          std::vector<book::Output>{
              book::Error{book::ErrorCode::price_out_of_range, 2}});
  REQUIRE(book.apply(add(3, itch::Side::sell, 100, 1'000'000 + 4095 * 100))
              .size() == 1);
}

TEST_CASE("an order after the capacity gives an error") {
  book::Book book{book::Config{1, 100, 8192, 2}};
  book.apply(add(1, itch::Side::buy, 10, 1'000'000));
  book.apply(add(2, itch::Side::buy, 10, 1'000'000));
  REQUIRE(book.apply(add(3, itch::Side::buy, 10, 1'000'000)) ==
          std::vector<book::Output>{book::Error{book::ErrorCode::book_full, 3}});
}
