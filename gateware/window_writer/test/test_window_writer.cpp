#include "Vwindow_writer_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// One byte of the stream: a command (D/C low) or data (D/C high).
struct Word {
  bool data_flag;
  std::uint8_t value;

  bool operator==(const Word&) const = default;
};

Word command(std::uint8_t value) { return {false, value}; }
Word data(std::uint8_t value) { return {true, value}; }

// A window of the display: columns x0 to x1 and rows y0 to y1.
struct Window {
  unsigned x0;
  unsigned x1;
  unsigned y0;
  unsigned y1;
};

// What the bus shows during a run.
struct Run {
  std::vector<Word> words;
  std::size_t done_pulses;
  bool sent_after_done;
};

std::vector<Word> expected_words(const Window& window);
Run run(const Window& window, const std::vector<bool>& ready_pattern);

const std::vector<bool> always_ready{true};

}  // namespace

namespace rc {

// Windows inside a display of 40 x 40 pixels, with x0 <= x1 and y0 <= y1.
template <>
struct Arbitrary<Window> {
  static Gen<Window> arbitrary() {
    return gen::mapcat(gen::pair(gen::inRange(0u, 40u), gen::inRange(0u, 40u)),
                       [](const std::pair<unsigned, unsigned>& start) {
                         return gen::map(
                             gen::pair(gen::inRange(start.first, 40u),
                                       gen::inRange(start.second, 40u)),
                             [start](const std::pair<unsigned, unsigned>& end) {
                               return Window{start.first, end.first,
                                             start.second, end.second};
                             });
                       });
  }
};

}  // namespace rc

TEST_CASE("the stream sets the window, then sends each pixel of it in rows") {
  rc::prop("stream(window) == address window + memory write + pixels",
           [](const Window& window) {
             RC_ASSERT(run(window, always_ready).words ==
                       expected_words(window));
           });
}

TEST_CASE("done is high once, after the last pixel, and nothing comes after") {
  rc::prop("one done pulse, and no byte after it", [](const Window& window) {
    const Run result = run(window, always_ready);
    RC_ASSERT(result.done_pulses == 1u);
    RC_ASSERT(!result.sent_after_done);
  });
}

TEST_CASE("the window stream does not depend on when the sink is ready") {
  rc::prop("stream(any pattern) == stream(always ready)",
           [](const Window& window, std::vector<bool> pattern) {
             pattern.push_back(true);
             RC_ASSERT(run(window, pattern).words == expected_words(window));
           });
}

TEST_CASE("a window of one pixel sends one pixel") {
  const Window window{7, 7, 9, 9};
  REQUIRE(run(window, always_ready).words.size() == 11 + 2);
}

namespace {

void append_address(std::vector<Word>& words, std::uint8_t code,
                    unsigned first, unsigned last) {
  words.push_back(command(code));
  words.push_back(data(static_cast<std::uint8_t>(first >> 8)));
  words.push_back(data(static_cast<std::uint8_t>(first & 0xff)));
  words.push_back(data(static_cast<std::uint8_t>(last >> 8)));
  words.push_back(data(static_cast<std::uint8_t>(last & 0xff)));
}

// Column address set, page address set, memory write, then the colour
// {y, x} of each pixel, row by row, high byte first.
std::vector<Word> expected_words(const Window& window) {
  std::vector<Word> words;
  append_address(words, 0x2a, window.x0, window.x1);
  append_address(words, 0x2b, window.y0, window.y1);
  words.push_back(command(0x2c));
  for (unsigned y = window.y0; y <= window.y1; ++y) {
    for (unsigned x = window.x0; x <= window.x1; ++x) {
      words.push_back(data(static_cast<std::uint8_t>(y)));
      words.push_back(data(static_cast<std::uint8_t>(x)));
    }
  }
  return words;
}

// Starts the writer with <window> in cycle 5, with a sink whose readiness
// in cycle n is ready_pattern[n mod size], and runs the clock until the
// stream has been silent for 100 cycles after done.
Run run(const Window& window, const std::vector<bool>& ready_pattern) {
  constexpr std::size_t start_cycle = 5;
  constexpr std::size_t cycle_limit = 200'000;
  constexpr std::size_t silence = 100;
  VerilatedContext context;
  Vwindow_writer_tb writer{&context};
  Run result{{}, 0, false};
  std::size_t done_cycle = cycle_limit;

  writer.clk = 0;
  writer.start = 0;
  writer.eval();
  for (std::size_t cycle = 0; cycle < cycle_limit && cycle < done_cycle + silence;
       ++cycle) {
    writer.start = cycle == start_cycle;
    writer.x0 = static_cast<std::uint16_t>(window.x0);
    writer.x1 = static_cast<std::uint16_t>(window.x1);
    writer.y0 = static_cast<std::uint16_t>(window.y0);
    writer.y1 = static_cast<std::uint16_t>(window.y1);
    writer.ready = ready_pattern[cycle % ready_pattern.size()];
    writer.eval();
    if (writer.done != 0) {
      ++result.done_pulses;
      done_cycle = cycle;
    }
    if (writer.valid != 0 && writer.ready != 0) {
      result.words.push_back({writer.dc != 0, writer.data});
      result.sent_after_done = result.sent_after_done || result.done_pulses > 0;
    }
    writer.clk = 1;
    writer.eval();
    writer.clk = 0;
    writer.eval();
  }
  return result;
}

}  // namespace
