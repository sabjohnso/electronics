#include "Vbook_engine_tb.h"
#include "generators.hpp"

#include <book/book.hpp>
#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <optional>
#include <vector>

namespace {

// The configuration of book_engine_tb.v.
const book::Config config{1, 100, 64, 12};

// A command of itch_parser.v.
struct Command {
  std::uint8_t op;  // 0 add, 1 reduce, 2 delete, 3 replace, 4 reset
  std::uint64_t reference;
  std::uint64_t new_reference;
  bool sell;
  std::uint32_t shares;
  std::uint32_t price;
};

// The command that itch_parser gives for <message> (its test checks this).
std::optional<Command> command_of(const itch::Message& message) {
  return std::visit(
      [](const auto& m) -> std::optional<Command> {
        using T = std::decay_t<decltype(m)>;
        if constexpr (std::is_same_v<T, itch::SystemEvent>) {
          return m.code == 'O' ? std::optional{Command{4, 0, 0, false, 0, 0}}
                               : std::nullopt;
        } else if (m.header.locate != config.locate) {
          return std::nullopt;
        } else if constexpr (std::is_same_v<T, itch::AddOrder>) {
          return Command{0, m.reference, 0, m.side == itch::Side::sell,
                         m.shares, m.price};
        } else if constexpr (std::is_same_v<T, itch::OrderExecuted> ||
                             std::is_same_v<T, itch::OrderCancel>) {
          return Command{1, m.reference, 0, false, m.shares, 0};
        } else if constexpr (std::is_same_v<T, itch::OrderDelete>) {
          return Command{2, m.reference, 0, false, 0, 0};
        } else {
          return Command{3, m.original, m.reference, false, m.shares, m.price};
        }
      },
      message);
}

// The clock of a book_engine_tb, with an encoder that is always ready.
class Engine {
 public:
  Engine() {
    bench_.clk = 0;
    bench_.command_valid = 0;
    bench_.event_ready = 1;
    bench_.eval();
  }

  // The outputs of one command.
  std::vector<book::Output> run(const Command& command) {
    events_.clear();
    while (!bench_.command_ready) {
      tick();
    }
    bench_.command_valid = 1;
    bench_.command_op = command.op;
    bench_.order_reference = command.reference;
    bench_.new_reference = command.new_reference;
    bench_.sell = command.sell;
    bench_.shares = command.shares;
    bench_.price = command.price;
    tick();
    bench_.command_valid = 0;
    for (int cycle = 0; cycle < 100'000 && !bench_.command_ready; ++cycle) {
      tick();
    }
    RC_ASSERT(bench_.command_ready != 0);
    return events_;
  }

 private:
  void tick() {
    const bool event = bench_.event_valid && bench_.event_ready;
    if (event && bench_.event_error) {
      events_.push_back(book::Error{static_cast<book::ErrorCode>(bench_.error_code),
                                    bench_.error_reference});
    } else if (event) {
      events_.push_back(book::TopOfBook{bench_.bid_price, bench_.bid_size,
                                        bench_.ask_price, bench_.ask_size});
    }
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vbook_engine_tb bench_{&context_};
  std::vector<book::Output> events_;
};

}  // namespace

TEST_CASE("the engine gives the outputs of book::Book for each message") {
  rc::prop("engine(command(m)) == book.apply(m)", [] {
    const auto messages = book::test::stream(*book::test::steps());
    Engine engine;
    book::Book book{config};
    for (const itch::Message& message : messages) {
      const std::vector<book::Output> expected = book.apply(message);
      const std::optional<Command> command = command_of(message);
      const std::vector<book::Output> outputs =
          command ? engine.run(*command) : std::vector<book::Output>{};
      RC_ASSERT(outputs == expected);
    }
  });
}

TEST_CASE("the engine gives the top of a first order") {
  Engine engine;
  REQUIRE(engine.run({0, 1, 0, false, 100, 1'000'000}) ==
          std::vector<book::Output>{book::TopOfBook{1'000'000, 100, 0, 0}});
}
