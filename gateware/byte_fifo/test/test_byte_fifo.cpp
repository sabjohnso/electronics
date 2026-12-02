#include "Vbyte_fifo_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

namespace {

// The size in byte_fifo_tb.v.
constexpr std::size_t places = 8;

// One clock cycle: a write of <value> if <write>, and a read request if
// <read>.
struct Cycle {
  bool write;
  std::uint8_t value;
  bool read;
};

}  // namespace

TEST_CASE("the FIFO gives the bytes of a queue, and drops a byte when full") {
  rc::prop("fifo(cycles) == deque(cycles)", [] {
    const auto cycles = *rc::gen::container<std::vector<Cycle>>(
        rc::gen::build<Cycle>(rc::gen::set(&Cycle::write),
                              rc::gen::set(&Cycle::value),
                              rc::gen::set(&Cycle::read)));
    VerilatedContext context;
    Vbyte_fifo_tb fifo{&context};
    std::deque<std::uint8_t> model;
    bool dropped = false;
    std::vector<std::uint8_t> received;
    std::vector<std::uint8_t> expected;
    fifo.clk = 0;
    fifo.in_valid = 0;
    fifo.read_enable = 0;
    fifo.eval();
    for (const Cycle& c : cycles) {
      RC_ASSERT((fifo.empty != 0) == model.empty());
      const bool read = c.read && !model.empty();
      if (read) {
        expected.push_back(model.front());
        model.pop_front();
      }
      if (c.write) {
        if (model.size() < places) {
          model.push_back(c.value);
        } else {
          dropped = true;
        }
      }
      fifo.in_valid = c.write;
      fifo.in_data = c.value;
      fifo.read_enable = read;
      fifo.clk = 1;
      fifo.eval();
      fifo.clk = 0;
      fifo.eval();
      if (fifo.out_valid) {
        received.push_back(fifo.out_data);
      }
    }
    fifo.in_valid = 0;
    fifo.read_enable = 0;
    fifo.clk = 1;
    fifo.eval();
    fifo.clk = 0;
    fifo.eval();
    if (fifo.out_valid) {
      received.push_back(fifo.out_data);
    }
    RC_ASSERT(received == expected);
    RC_ASSERT((fifo.overflow != 0) == dropped);
  });
}
