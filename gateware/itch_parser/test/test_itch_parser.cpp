#include "Vitch_parser.h"
#include "generators.hpp"

#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace {

// The command codes of itch_parser.v.
enum Op : std::uint8_t { add = 0, reduce = 1, erase = 2, replace = 3, reset = 4 };

// A command, with only the fields of its operation; the others are 0.
struct Command {
  std::uint8_t op;
  std::uint64_t reference;
  std::uint64_t new_reference;
  bool sell;
  std::uint32_t shares;
  std::uint32_t price;

  bool operator==(const Command&) const = default;
};

Command normalized(Command command) {
  switch (command.op) {
    case reduce:
      return {reduce, command.reference, 0, false, command.shares, 0};
    case erase:
      return {erase, command.reference, 0, false, 0, 0};
    case reset:
      return {reset, 0, 0, false, 0, 0};
    case replace:
      command.sell = false;
      return command;
    default:
      command.new_reference = 0;
      return command;
  }
}

// The command of <bytes> for the stock locate 1, from libs/itch.  A start
// of messages is for all the stock locates.
std::optional<Command> expected(const std::vector<std::uint8_t>& bytes) {
  const std::optional<itch::Message> message = itch::parse(bytes);
  if (!message) {
    return std::nullopt;
  }
  return std::visit(
      [](const auto& m) -> std::optional<Command> {
        using T = std::decay_t<decltype(m)>;
        if constexpr (std::is_same_v<T, itch::SystemEvent>) {
          return m.code == 'O' ? std::optional{Command{reset, 0, 0, false, 0, 0}}
                               : std::nullopt;
        } else if (m.header.locate != 1) {
          return std::nullopt;
        } else if constexpr (std::is_same_v<T, itch::AddOrder>) {
          return Command{add, m.reference, 0, m.side == itch::Side::sell,
                         m.shares, m.price};
        } else if constexpr (std::is_same_v<T, itch::OrderExecuted> ||
                             std::is_same_v<T, itch::OrderCancel>) {
          return Command{reduce, m.reference, 0, false, m.shares, 0};
        } else if constexpr (std::is_same_v<T, itch::OrderDelete>) {
          return Command{erase, m.reference, 0, false, 0, 0};
        } else {
          return Command{replace, m.original, m.reference, false, m.shares,
                         m.price};
        }
      },
      *message);
}

// The reference of the probe that the parser gives for <bytes>: byte 18 of
// an order message for the stock locate 1 completes its reference, at
// bytes 11 to 18.
std::optional<std::uint64_t> expected_probe(const std::vector<std::uint8_t>& bytes) {
  const std::vector<std::uint8_t> order_types{'A', 'F', 'E', 'C', 'X', 'D', 'U'};
  if (bytes.size() < 19 ||
      std::find(order_types.begin(), order_types.end(), bytes[0]) == order_types.end() ||
      (bytes[1] << 8 | bytes[2]) != 1) {
    return std::nullopt;
  }
  std::uint64_t reference = 0;
  for (std::size_t i = 11; i <= 18; ++i) {
    reference = reference << 8 | bytes[i];
  }
  return reference;
}

// The commands of the messages <payloads>, framed as message_framer does,
// with <gap> idle cycles after each byte.  <probes>, if given, gets the
// reference of each probe.
std::vector<Command> run(const std::vector<std::vector<std::uint8_t>>& payloads,
                         unsigned gap,
                         std::vector<std::uint64_t>* probes = nullptr) {
  VerilatedContext context;
  Vitch_parser parser{&context};
  std::vector<Command> commands;
  const auto tick = [&parser, &commands, probes] {
    parser.clk = 1;
    parser.eval();
    parser.clk = 0;
    parser.eval();
    if (parser.probe_valid && probes != nullptr) {
      probes->push_back(parser.order_reference);
    }
    if (parser.command_valid) {
      commands.push_back(normalized(
          {parser.command_op, parser.order_reference, parser.new_reference,
           parser.sell != 0, parser.shares, parser.price}));
    }
  };
  parser.clk = 0;
  parser.in_valid = 0;
  parser.eval();
  for (const std::vector<std::uint8_t>& payload : payloads) {
    for (std::size_t i = 0; i < payload.size(); ++i) {
      parser.in_valid = 1;
      parser.in_byte = payload[i];
      parser.in_first = i == 0;
      parser.in_last = i + 1 == payload.size();
      tick();
      parser.in_valid = 0;
      for (unsigned idle = 0; idle < gap; ++idle) {
        tick();
      }
    }
  }
  for (int idle = 0; idle < 4; ++idle) {
    tick();
  }
  return commands;
}

// A message of the subset for the stock locate 1 or 2, or random bytes.
rc::Gen<std::vector<std::uint8_t>> payload() {
  return rc::gen::oneOf(
      rc::gen::map(rc::gen::pair(itch::test::message(),
                                 rc::gen::element<std::uint16_t>(std::uint16_t{1}, std::uint16_t{1},
                                                             std::uint16_t{1}, std::uint16_t{2})),
                   [](std::pair<itch::Message, std::uint16_t> pair) {
                     std::visit([&pair](auto& m) { m.header.locate = pair.second; },
                                pair.first);
                     return itch::serialize(pair.first);
                   }),
      rc::gen::nonEmpty(rc::gen::container<std::vector<std::uint8_t>>(
          rc::gen::elementOf(std::vector<std::uint8_t>{'A', 'F', 'E', 'C', 'X', 'D',
                                                       'U', 'S', 'B', 0, 1, 0xff}))));
}

}  // namespace

TEST_CASE("the parser gives the command of each message as libs/itch") {
  rc::prop("parser(ms) == commands of parse(ms) for the stock locate 1", [] {
    const auto payloads =
        *rc::gen::container<std::vector<std::vector<std::uint8_t>>>(payload());
    const auto gap = *rc::gen::inRange(0U, 3U);
    std::vector<Command> commands;
    for (const auto& bytes : payloads) {
      if (const auto command = expected(bytes)) {
        commands.push_back(*command);
      }
    }
    RC_ASSERT(run(payloads, gap) == commands);
  });
}

TEST_CASE("the parser gives the reference of each order message early") {
  rc::prop("probes(ms) == references at byte 18 for the stock locate 1", [] {
    const auto payloads =
        *rc::gen::container<std::vector<std::vector<std::uint8_t>>>(payload());
    const auto gap = *rc::gen::inRange(0U, 3U);
    std::vector<std::uint64_t> expected;
    for (const auto& bytes : payloads) {
      if (const auto reference = expected_probe(bytes)) {
        expected.push_back(*reference);
      }
    }
    std::vector<std::uint64_t> probes;
    run(payloads, gap, &probes);
    RC_ASSERT(probes == expected);
  });
}

TEST_CASE("an Add Order with another side gives no command") {
  itch::AddOrder add_order{{1, 0, 0}, 7, itch::Side::buy, 10, {}, 100, {}};
  std::vector<std::uint8_t> bytes = itch::serialize(add_order);
  bytes[19] = 'Q';
  REQUIRE(run({bytes}, 0).empty());
}
