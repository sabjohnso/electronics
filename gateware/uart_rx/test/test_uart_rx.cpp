#include "Vuart_rx_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

namespace {

// The value in uart_rx_tb.v.
constexpr unsigned clks_per_bit = 32;

// A byte that the model transmitter sends: the idle time before it, and
// its bit time, which can be up to 3 % off.
struct Frame {
  std::uint8_t value;
  unsigned idle_cycles;
  unsigned bit_cycles;
};

std::vector<bool> line_levels(const std::vector<Frame>& frames);
std::vector<std::uint8_t> receive(const std::vector<bool>& levels);
std::vector<std::uint8_t> values_of(const std::vector<Frame>& frames);

}  // namespace

namespace rc {

template <>
struct Arbitrary<Frame> {
  static Gen<Frame> arbitrary() {
    return gen::build<Frame>(
        gen::set(&Frame::value),
        gen::set(&Frame::idle_cycles, gen::inRange(0u, 100u)),
        gen::set(&Frame::bit_cycles,
                 gen::inRange(clks_per_bit - 1, clks_per_bit + 2)));
  }
};

}  // namespace rc

TEST_CASE("the receiver gets each byte that a transmitter sends") {
  rc::prop("receive(transmit(bytes)) == bytes",
           [](const std::vector<Frame>& frames) {
             RC_ASSERT(receive(line_levels(frames)) == values_of(frames));
           });
}

TEST_CASE("the receiver gets nothing from an idle line") {
  REQUIRE(receive(std::vector<bool>(1000, true)).empty());
}

TEST_CASE("the receiver ignores a short low pulse on the line") {
  std::vector<bool> levels(200, true);
  for (unsigned cycle = 50; cycle < 50 + clks_per_bit / 4; ++cycle) {
    levels[cycle] = false;
  }
  REQUIRE(receive(levels).empty());
}

TEST_CASE("the receiver drops a frame with a low stop bit") {
  rc::prop("no byte from a frame whose stop bit is low",
           [](std::uint8_t value) {
             std::vector<bool> levels(50, true);
             levels.insert(levels.end(), clks_per_bit, false);  // start bit
             for (unsigned bit = 0; bit < 8; ++bit) {
               levels.insert(levels.end(), clks_per_bit,
                             ((value >> bit) & 1) != 0);
             }
             levels.insert(levels.end(), clks_per_bit, false);  // stop bit
             levels.insert(levels.end(), 20 * clks_per_bit, true);
             const std::vector<std::uint8_t> received = receive(levels);
             RC_ASSERT(received.empty());
           });
}

namespace {

std::vector<std::uint8_t> values_of(const std::vector<Frame>& frames) {
  std::vector<std::uint8_t> values;
  for (const Frame& frame : frames) {
    values.push_back(frame.value);
  }
  return values;
}

void append(std::vector<bool>& levels, bool level, unsigned cycles) {
  levels.insert(levels.end(), cycles, level);
}

// The level of the line in each clock cycle: 8N1 frames (a low start bit,
// 8 data bits from the least significant bit, a high stop bit), then idle.
std::vector<bool> line_levels(const std::vector<Frame>& frames) {
  std::vector<bool> levels;
  for (const Frame& frame : frames) {
    append(levels, true, frame.idle_cycles);
    append(levels, false, frame.bit_cycles);
    for (unsigned bit = 0; bit < 8; ++bit) {
      append(levels, ((frame.value >> bit) & 1) != 0, frame.bit_cycles);
    }
    append(levels, true, frame.bit_cycles);
  }
  append(levels, true, 4 * clks_per_bit);
  return levels;
}

// Drives the line with <levels>, one level for each clock cycle, and
// returns each byte that the receiver reports.
std::vector<std::uint8_t> receive(const std::vector<bool>& levels) {
  VerilatedContext context;
  Vuart_rx_tb receiver{&context};
  std::vector<std::uint8_t> received;
  receiver.clk = 0;
  receiver.rx = 1;
  receiver.eval();
  for (const bool level : levels) {
    receiver.rx = level;
    receiver.clk = 1;
    receiver.eval();
    if (receiver.valid != 0) {
      received.push_back(receiver.data);
    }
    receiver.clk = 0;
    receiver.eval();
  }
  return received;
}

}  // namespace
