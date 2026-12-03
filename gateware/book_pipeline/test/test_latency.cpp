// The latency benchmark of book_pipeline: the clock cycles from the last
// byte of a message to the first byte of its answer, for a fixed sequence
// of messages.  Each step has a budget, the cycles of the current design;
// a change that makes a step slower fails the test, and a change that
// makes it faster lowers the budget.  Run with -s to see the cycles.

#include "Vbook_pipeline_tb.h"

#include <itch/frame.hpp>
#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace {

// The clock cycles from one input byte to the next.
constexpr long byte_cycles = 20;

// The most cycles that a step waits for its answer.
constexpr long answer_cycles = 20'000;

// A book_pipeline_tb with a clock, a stream of input bytes and a count of
// the cycles.
class Pipeline {
 public:
  Pipeline() {
    bench_.clk = 0;
    bench_.in_valid = 0;
    bench_.out_ready = 1;
    bench_.eval();
    wait(answer_cycles);  // the clear of the memories after power-on
  }

  // The cycles from the last byte of <message> to the first byte of its
  // answer, or nothing for no answer.
  std::optional<long> latency(const itch::Message& message) {
    const std::vector<std::uint8_t> frame = itch::frame(message);
    first_output_.reset();
    for (const std::uint8_t byte : frame) {
      last_input_ = cycle_;
      bench_.in_valid = 1;
      bench_.in_byte = byte;
      tick();
      bench_.in_valid = 0;
      wait(byte_cycles - 1);
    }
    wait(answer_cycles);
    if (!first_output_) {
      return std::nullopt;
    }
    return *first_output_ - last_input_;
  }

 private:
  void wait(long cycles) {
    for (long i = 0; i < cycles; ++i) {
      tick();
    }
  }

  void tick() {
    if (bench_.out_valid && bench_.out_ready && !first_output_) {
      first_output_ = cycle_;
    }
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
    ++cycle_;
  }

  VerilatedContext context_;
  Vbook_pipeline_tb bench_{&context_};
  long cycle_ = 0;
  long last_input_ = 0;
  std::optional<long> first_output_;
};

struct Step {
  std::string label;
  itch::Message message;
  std::optional<long> budget;  // nothing: the step has no answer
};

const itch::Header header{1, 0, 0};

itch::Message add(std::uint64_t reference, itch::Side side,
                  std::uint32_t price) {
  return itch::AddOrder{header, reference, side, 100, {}, price, {}};
}

itch::Message erase(std::uint64_t reference) {
  return itch::OrderDelete{header, reference};
}

// The ladders of book_pipeline_tb have 64 ticks.  The first price,
// $100.00, puts the base 32 ticks below it, at $99.68.
const std::vector<Step> steps{
    {"add, first bid", add(1, itch::Side::buy, 1'000'000), 25},
    {"add, better bid", add(2, itch::Side::buy, 1'000'100), 25},
    {"add, below the best bid", add(3, itch::Side::buy, 999'900), std::nullopt},
    {"execute part of the best bid", itch::OrderExecuted{header, 2, 10, 0, {}}, 17},
    {"delete the best bid, next level 1 tick down", erase(2), 32},
    {"add, first ask", add(4, itch::Side::sell, 1'003'000), 25},
    {"add, better ask", add(5, itch::Side::sell, 1'000'200), 25},
    {"delete the best ask, next level 28 ticks up", erase(5), 28},
    {"replace the best bid", itch::OrderReplace{header, 1, 6, 30, 1'000'100}, 33},
    {"delete an unknown order", erase(99), 11},
    {"delete below the best bid", erase(3), std::nullopt},
    {"add at the bottom of the ladder", add(7, itch::Side::buy, 996'800), std::nullopt},
    {"delete the best bid, next level 33 ticks down", erase(6), 32},
    {"start of messages", itch::SystemEvent{{0, 0, 0}, 'O'}, 136},
};

}  // namespace

TEST_CASE("the pipeline answers each step within its cycle budget", "[latency]") {
  Pipeline pipeline;
  for (const Step& step : steps) {
    INFO(step.label);
    const std::optional<long> cycles = pipeline.latency(step.message);
    REQUIRE(cycles.has_value() == step.budget.has_value());
    if (step.budget) {
      CHECK(*cycles <= *step.budget);
    }
  }
}
