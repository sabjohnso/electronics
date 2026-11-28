// Test support for the ILI9341 stream: a model sink that records each byte
// that the generator sends, and the setup words of the data sheet.
#pragma once

#include <verilated.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ili9341_test {

// One byte of the stream: a command (D/C low) or data (D/C high).
struct Word {
  bool data_flag;
  std::uint8_t value;

  bool operator==(const Word&) const = default;
};

inline Word command(std::uint8_t value) { return {false, value}; }
inline Word data(std::uint8_t value) { return {true, value}; }

// A byte of the stream, and the clock cycle in which the sink took it.
struct Transfer {
  Word word;
  std::size_t cycle;
};

// The setup commands from the ILI9341 data sheet, in the order of the
// stream, for a display of <width> x <height> pixels.
inline std::vector<Word> setup_words(unsigned width, unsigned height) {
  const unsigned last_column = width - 1;
  const unsigned last_page = height - 1;
  const auto high = [](unsigned value) {
    return data(static_cast<std::uint8_t>(value >> 8));
  };
  const auto low = [](unsigned value) {
    return data(static_cast<std::uint8_t>(value & 0xff));
  };
  return {
      command(0x01),              // software reset
      command(0x11),              // sleep out
      command(0x3a), data(0x55),  // 16 bits for each pixel
      command(0x36), data(0x48),  // memory access control
      command(0x29),              // display on
      command(0x2a),              // column address set
      data(0), data(0), high(last_column), low(last_column),
      command(0x2b),              // page address set
      data(0), data(0), high(last_page), low(last_page),
      command(0x2c),              // memory write
  };
}

inline std::vector<Word> words_of(const std::vector<Transfer>& transfers) {
  std::vector<Word> words;
  for (const Transfer& transfer : transfers) {
    words.push_back(transfer.word);
  }
  return words;
}

// Runs a generator <Model> with a sink whose readiness in cycle n is
// ready_pattern[n mod size], until the stream is silent for <silence>
// cycles.
template <typename Model>
std::vector<Transfer> stream(const std::vector<bool>& ready_pattern,
                             std::size_t silence) {
  VerilatedContext context;
  Model generator{&context};
  std::vector<Transfer> transfers;
  std::size_t last_transfer = 0;

  generator.clk = 0;
  generator.eval();
  for (std::size_t cycle = 0; cycle < last_transfer + silence; ++cycle) {
    generator.ready = ready_pattern[cycle % ready_pattern.size()];
    generator.eval();
    if (generator.valid != 0 && generator.ready != 0) {
      transfers.push_back({{generator.dc != 0, generator.data}, cycle});
      last_transfer = cycle;
    }
    generator.clk = 1;
    generator.eval();
    generator.clk = 0;
    generator.eval();
  }
  return transfers;
}

// The bytes of a stream that does not end, and the clock cycles in which
// <frame_done> is high.
struct Recording {
  std::vector<Transfer> transfers;
  std::vector<std::size_t> frame_done_cycles;
};

// Runs a generator <Model> with a sink whose readiness in cycle n is
// ready_pattern[n mod size], until the sink has taken <transfer_count>
// bytes, or for at most <cycle_limit> clock cycles.
template <typename Model>
Recording record(const std::vector<bool>& ready_pattern,
                 std::size_t transfer_count, std::size_t cycle_limit) {
  VerilatedContext context;
  Model generator{&context};
  Recording recording;

  generator.clk = 0;
  generator.eval();
  for (std::size_t cycle = 0;
       recording.transfers.size() < transfer_count && cycle < cycle_limit;
       ++cycle) {
    generator.ready = ready_pattern[cycle % ready_pattern.size()];
    generator.eval();
    if (generator.frame_done != 0) {
      recording.frame_done_cycles.push_back(cycle);
    }
    if (generator.valid != 0 && generator.ready != 0) {
      recording.transfers.push_back({{generator.dc != 0, generator.data}, cycle});
    }
    generator.clk = 1;
    generator.eval();
    generator.clk = 0;
    generator.eval();
  }
  return recording;
}

}  // namespace ili9341_test
