#include "Vuart_tx_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The value in uart_tx_tb.v.
constexpr std::size_t clks_per_bit = 16;

// A frame is a start bit, 8 data bits and a stop bit.
constexpr std::size_t frame_cycles = 10 * clks_per_bit;

// A byte to send, and the clock cycles that the sender waits before it
// offers the byte.
struct Offer {
  std::uint8_t value;
  std::uint8_t wait_cycles;
};

// What a run shows: the bytes that uart_rx receives, the cycles from each
// acceptance to the next high <ready>, and the line before the first byte.
struct Run {
  std::vector<std::uint8_t> received;
  std::vector<std::size_t> busy_cycles;
  bool line_low_before_start;
};

Run transmit(const std::vector<Offer>& offers);

std::vector<std::uint8_t> values_of(const std::vector<Offer>& offers) {
  std::vector<std::uint8_t> values;
  for (const Offer& offer : offers) {
    values.push_back(offer.value);
  }
  return values;
}

}  // namespace

namespace rc {

template <>
struct Arbitrary<Offer> {
  static Gen<Offer> arbitrary() {
    return gen::build<Offer>(gen::set(&Offer::value),
                             gen::set(&Offer::wait_cycles,
                                      gen::inRange<std::uint8_t>(0, 40)));
  }
};

}  // namespace rc

TEST_CASE("the line idles high before the first byte") {
  REQUIRE_FALSE(transmit({}).line_low_before_start);
}

TEST_CASE("uart_rx receives each byte that uart_tx sends") {
  rc::prop("receive(send(bytes)) == bytes",
           [](const std::vector<Offer>& offers) {
             RC_ASSERT(transmit(offers).received == values_of(offers));
           });
}

TEST_CASE("each byte keeps the transmitter busy for one frame") {
  rc::prop("busy cycles == 10 bit times",
           [](const std::vector<Offer>& offers) {
             for (std::size_t cycles : transmit(offers).busy_cycles) {
               RC_ASSERT(cycles == frame_cycles);
             }
           });
}

namespace {

// The clock of a uart_tx_tb, with a record of what the receiver gets.
class Line {
 public:
  Line() : bench_{&context_} {
    bench_.clk = 0;
    bench_.valid = 0;
    bench_.eval();
  }

  void wait(std::size_t cycles) {
    for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
      tick();
    }
  }

  // Offers <value> until the transmitter accepts it, then counts the cycles
  // until <ready> is high again.
  void send(std::uint8_t value) {
    bench_.valid = 1;
    bench_.data = value;
    while (!bench_.ready) {
      tick();
    }
    tick();
    bench_.valid = 0;
    bench_.eval();
    std::size_t busy = 0;
    while (!bench_.ready) {
      tick();
      ++busy;
    }
    // The start bit begins at the acceptance edge, so the edges after it
    // until <ready> is high are the cycles of the frame.
    busy_cycles_.push_back(busy);
  }

  // Runs the clock until the receiver has the last stop bit.
  void drain() { wait(2 * frame_cycles); }

  bool line_low() const { return bench_.tx == 0; }

  Run result(bool line_low_before_start) const {
    return {received_, busy_cycles_, line_low_before_start};
  }

 private:
  void tick() {
    bench_.clk = 1;
    bench_.eval();
    if (bench_.received_valid) {
      received_.push_back(bench_.received);
    }
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vuart_tx_tb bench_;
  std::vector<std::uint8_t> received_;
  std::vector<std::size_t> busy_cycles_;
};

Run transmit(const std::vector<Offer>& offers) {
  Line line;
  bool low_before_start = false;
  for (std::size_t cycle = 0; cycle < frame_cycles; ++cycle) {
    low_before_start = low_before_start || line.line_low();
    line.wait(1);
  }
  for (const Offer& offer : offers) {
    line.wait(offer.wait_cycles);
    line.send(offer.value);
  }
  line.drain();
  return line.result(low_before_start);
}

}  // namespace
