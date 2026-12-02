#include "Voutput_encoder.h"
#include "generators.hpp"

#include <book/book.hpp>
#include <book/output.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

namespace {

// The bytes of <outputs>, with a byte side that waits <stalls[i]> cycles
// before it takes a byte.
std::vector<std::uint8_t> run(const std::vector<book::Output>& outputs,
                              const std::vector<std::uint8_t>& stalls) {
  VerilatedContext context;
  Voutput_encoder encoder{&context};
  std::vector<std::uint8_t> bytes;
  std::size_t stall_index = 0;
  unsigned waited = 0;
  const auto tick = [&] {
    const unsigned stall =
        stalls.empty() ? 0 : stalls[stall_index % stalls.size()];
    encoder.byte_ready = waited >= stall;
    encoder.eval();
    if (encoder.byte_valid && encoder.byte_ready) {
      bytes.push_back(encoder.byte_data);
      ++stall_index;
      waited = 0;
    } else {
      ++waited;
    }
    encoder.clk = 1;
    encoder.eval();
    encoder.clk = 0;
    encoder.eval();
  };
  encoder.clk = 0;
  encoder.event_valid = 0;
  encoder.byte_ready = 0;
  encoder.eval();
  for (const book::Output& output : outputs) {
    encoder.event_valid = 1;
    if (const auto* top = std::get_if<book::TopOfBook>(&output)) {
      encoder.event_error = 0;
      encoder.bid_price = top->bid_price;
      encoder.bid_size = top->bid_size;
      encoder.ask_price = top->ask_price;
      encoder.ask_size = top->ask_size;
    } else {
      const auto& error = std::get<book::Error>(output);
      encoder.event_error = 1;
      encoder.error_code = static_cast<std::uint8_t>(error.code);
      encoder.error_reference = error.reference;
    }
    encoder.eval();
    while (!encoder.event_ready) {
      tick();
    }
    tick();
    encoder.event_valid = 0;
  }
  for (int cycle = 0; cycle < 2000; ++cycle) {
    tick();
  }
  return bytes;
}

}  // namespace

TEST_CASE("the encoder gives the bytes of book::encode") {
  rc::prop("encoder(os) == concat(encode(o) for o in os)", [] {
    const auto outputs =
        *rc::gen::container<std::vector<book::Output>>(book::test::output());
    const auto stalls = *rc::gen::container<std::vector<std::uint8_t>>(
        rc::gen::inRange<std::uint8_t>(0, 5));
    std::vector<std::uint8_t> expected;
    for (const book::Output& output : outputs) {
      const std::vector<std::uint8_t> bytes = book::encode(output);
      expected.insert(expected.end(), bytes.begin(), bytes.end());
    }
    RC_ASSERT(run(outputs, stalls) == expected);
  });
}
