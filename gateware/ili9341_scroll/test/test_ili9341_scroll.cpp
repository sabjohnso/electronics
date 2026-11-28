#include "Vili9341_scroll_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The values in ili9341_scroll_tb.v.
constexpr unsigned height = 5;
constexpr unsigned period_cycles = 20;

// The scroll commands that the tests look at.
constexpr std::size_t scrolls = 12;

// One byte of the stream: a command (D/C low) or data (D/C high).
struct Word {
  bool data_flag;
  std::uint8_t value;

  bool operator==(const Word&) const = default;
};

Word command(std::uint8_t value) { return {false, value}; }
Word data(std::uint8_t value) { return {true, value}; }

struct Transfer {
  Word word;
  std::size_t cycle;
};

// What the bus shows during a run.
struct Run {
  std::vector<Transfer> transfers;
  bool active_before_start;
  bool active_after_start;
};

std::vector<Word> expected_words();
Run run(const std::vector<bool>& ready_pattern, std::size_t start_cycle);
std::vector<Word> words_of(const std::vector<Transfer>& transfers);

const std::vector<bool> always_ready{true};

}  // namespace

TEST_CASE("the stream defines the scroll area, then moves the start line by one") {
  REQUIRE(words_of(run(always_ready, 10).transfers) == expected_words());
}

TEST_CASE("nothing is sent and the source is not active before start") {
  const Run result = run(always_ready, 10);
  REQUIRE_FALSE(result.active_before_start);
  REQUIRE(result.active_after_start);
  REQUIRE_FALSE(result.transfers.empty());
  REQUIRE(result.transfers.front().cycle > 10);
}

TEST_CASE("two scroll commands are at least one period apart") {
  const std::vector<Transfer> transfers = run(always_ready, 10).transfers;
  std::vector<std::size_t> scroll_cycles;
  for (const Transfer& transfer : transfers) {
    if (transfer.word == command(0x37)) {
      scroll_cycles.push_back(transfer.cycle);
    }
  }
  REQUIRE(scroll_cycles.size() == scrolls);
  for (std::size_t i = 1; i < scroll_cycles.size(); ++i) {
    REQUIRE(scroll_cycles[i] - scroll_cycles[i - 1] >= period_cycles);
  }
}

TEST_CASE("the scroll stream does not depend on when the sink is ready") {
  const std::vector<Word> expected = expected_words();
  rc::prop("stream(any pattern) == stream(always ready)",
           [&expected](std::vector<bool> pattern, std::uint8_t start_cycle) {
             pattern.push_back(true);
             RC_ASSERT(words_of(run(pattern, start_cycle).transfers) ==
                       expected);
           });
}

namespace {

// Vertical scrolling definition (0x33): top area 0, scroll area <height>,
// bottom area 0.  Then vertical scrolling start address (0x37) with the
// start lines 1, 2, 3 and so on, modulo <height>.
std::vector<Word> expected_words() {
  std::vector<Word> words{
      command(0x33),
      data(0),
      data(0),
      data(static_cast<std::uint8_t>(height >> 8)),
      data(static_cast<std::uint8_t>(height & 0xff)),
      data(0),
      data(0),
  };
  for (std::size_t n = 1; n <= scrolls; ++n) {
    const unsigned line = static_cast<unsigned>(n % height);
    words.push_back(command(0x37));
    words.push_back(data(static_cast<std::uint8_t>(line >> 8)));
    words.push_back(data(static_cast<std::uint8_t>(line & 0xff)));
  }
  return words;
}

std::vector<Word> words_of(const std::vector<Transfer>& transfers) {
  std::vector<Word> words;
  for (const Transfer& transfer : transfers) {
    words.push_back(transfer.word);
  }
  return words;
}

// Runs the source with a pulse on <start> in cycle <start_cycle>, and a
// sink whose readiness in cycle n is ready_pattern[n mod size], until the
// sink has taken the bytes of expected_words(), or for at most a fixed
// number of cycles.
Run run(const std::vector<bool>& ready_pattern, std::size_t start_cycle) {
  const std::size_t transfer_count = expected_words().size();
  constexpr std::size_t cycle_limit = 100'000;
  VerilatedContext context;
  Vili9341_scroll_tb source{&context};
  Run result{{}, false, false};

  source.clk = 0;
  source.start = 0;
  source.eval();
  for (std::size_t cycle = 0;
       result.transfers.size() < transfer_count && cycle < cycle_limit;
       ++cycle) {
    source.start = cycle == start_cycle;
    source.ready = ready_pattern[cycle % ready_pattern.size()];
    source.eval();
    if (cycle <= start_cycle) {
      result.active_before_start = result.active_before_start || source.active;
    } else {
      result.active_after_start = source.active != 0;
    }
    if (source.valid != 0 && source.ready != 0) {
      result.transfers.push_back({{source.dc != 0, source.data}, cycle});
    }
    source.clk = 1;
    source.eval();
    source.clk = 0;
    source.eval();
  }
  return result;
}

}  // namespace
