// The stream with REPEAT = 1: after the setup, it sends frame after frame.
#include "Vili9341_repeat_tb.h"
#include "ili9341_stream.hpp"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace ili9341_test;

namespace {

// The values in ili9341_repeat_tb.v.
constexpr unsigned width = 3;
constexpr unsigned height = 2;
constexpr std::size_t frames = 3;

// The words of one frame: the colour of pixel k is k, high byte first.
std::vector<Word> frame_words() {
  std::vector<Word> words;
  for (unsigned k = 0; k < width * height; ++k) {
    words.push_back(data(static_cast<std::uint8_t>(k >> 8)));
    words.push_back(data(static_cast<std::uint8_t>(k & 0xff)));
  }
  return words;
}

// The address window of the full display and the memory write command: the
// last 11 words of the setup.
std::vector<Word> window_words() {
  const std::vector<Word> setup = setup_words(width, height);
  return {setup.end() - 11, setup.end()};
}

// The setup and the first frame.  Then, for each of the other frames, the
// address window, the memory write command and the frame.
std::vector<Word> expected_words() {
  std::vector<Word> words = setup_words(width, height);
  const std::vector<Word> window = window_words();
  const std::vector<Word> frame = frame_words();
  words.insert(words.end(), frame.begin(), frame.end());
  for (std::size_t f = 1; f < frames; ++f) {
    words.insert(words.end(), window.begin(), window.end());
    words.insert(words.end(), frame.begin(), frame.end());
  }
  return words;
}

// The index in expected_words() of the last word of frame <f>.
std::size_t last_word_of_frame(std::size_t f) {
  const std::size_t setup_size = setup_words(width, height).size();
  const std::size_t frame_size = 2 * width * height;
  const std::size_t window_size = window_words().size();
  return setup_size + (f + 1) * frame_size + f * window_size - 1;
}

// A limit far above the cycles that the expected words need, so that a
// stream that stops makes the test fail and not hang.
constexpr std::size_t cycle_limit = 100'000;

Recording run(const std::vector<bool>& ready_pattern) {
  return record<Vili9341_repeat_tb>(ready_pattern, expected_words().size(),
                                    cycle_limit);
}

const std::vector<bool> always_ready{true};

}  // namespace

TEST_CASE("after the setup, the stream sends the window and a frame again") {
  REQUIRE(words_of(run(always_ready).transfers) == expected_words());
}

TEST_CASE("frame_done is high once after the last byte of each frame") {
  const Recording recording = run(always_ready);

  REQUIRE(recording.frame_done_cycles.size() >= frames - 1);
  for (std::size_t f = 0; f + 1 < frames; ++f) {
    // The last byte of frame f, and the first command after it.
    const std::size_t last = last_word_of_frame(f);
    const std::size_t next_command = last + 1;
    const std::size_t done = recording.frame_done_cycles.at(f);
    REQUIRE(recording.transfers.at(last).cycle < done);
    REQUIRE(done <= recording.transfers.at(next_command).cycle);
  }
}

TEST_CASE("the repeated stream does not depend on when the sink is ready") {
  const std::vector<Word> expected = expected_words();
  rc::prop("stream(any pattern) == stream(always ready)",
           [&expected](std::vector<bool> pattern) {
             pattern.push_back(true);
             RC_ASSERT(words_of(run(pattern).transfers) == expected);
           });
}
