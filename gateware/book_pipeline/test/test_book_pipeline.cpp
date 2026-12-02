#include "Vbook_pipeline_tb.h"
#include "generators.hpp"

#include <book/book.hpp>
#include <book/output.hpp>
#include <itch/frame.hpp>
#include <itch/message.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

namespace {

// The configuration of book_pipeline_tb.v.
const book::Config config{1, 100, 64, 12};

// The clock cycles from one input byte to the next, about the rate of a
// serial port that is much faster than the engine.
constexpr unsigned byte_cycles = 20;

}  // namespace

TEST_CASE("the pipeline gives the bytes of the outputs of book::Book") {
  rc::prop("pipeline(frames(ms)) == encode(book.apply(ms))", [] {
    const auto messages = book::test::stream(*book::test::steps());
    std::vector<std::uint8_t> stream;
    std::vector<std::uint8_t> expected;
    book::Book book{config};
    for (const itch::Message& message : messages) {
      const std::vector<std::uint8_t> frame = itch::frame(message);
      stream.insert(stream.end(), frame.begin(), frame.end());
      for (const book::Output& output : book.apply(message)) {
        const std::vector<std::uint8_t> bytes = book::encode(output);
        expected.insert(expected.end(), bytes.begin(), bytes.end());
      }
    }
    VerilatedContext context;
    Vbook_pipeline_tb pipeline{&context};
    std::vector<std::uint8_t> received;
    const auto tick = [&pipeline, &received] {
      if (pipeline.out_valid && pipeline.out_ready) {
        received.push_back(pipeline.out_byte);
      }
      pipeline.clk = 1;
      pipeline.eval();
      pipeline.clk = 0;
      pipeline.eval();
    };
    pipeline.clk = 0;
    pipeline.in_valid = 0;
    pipeline.out_ready = 1;
    pipeline.eval();
    for (std::uint8_t byte : stream) {
      pipeline.in_valid = 1;
      pipeline.in_byte = byte;
      tick();
      pipeline.in_valid = 0;
      for (unsigned cycle = 1; cycle < byte_cycles; ++cycle) {
        tick();
      }
    }
    for (int cycle = 0; cycle < 200'000; ++cycle) {
      tick();
    }
    RC_ASSERT(received == expected);
    RC_ASSERT(pipeline.overflow == 0);
  });
}
