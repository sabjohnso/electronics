#include "Vimage_loader_tb.h"

#include <cek/wire.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace {

// The value in image_loader_tb.v.
constexpr std::size_t max_words = 8;

// What the loader did: the memory that its writes give, and the image size
// at each loaded pulse.
struct Run {
  std::map<std::uint16_t, std::uint16_t> memory;
  std::vector<std::uint16_t> loaded_sizes;
};

Run receive(const std::vector<std::uint8_t>& bytes, std::uint8_t gap);

// Bytes that are not a frame: none of them is the load command.
std::vector<std::uint8_t> noise(std::vector<std::uint8_t> bytes) {
  std::erase(bytes, cek::load_command);
  return bytes;
}

std::vector<std::uint8_t> join(std::vector<std::uint8_t> first,
                               const std::vector<std::uint8_t>& second) {
  first.insert(first.end(), second.begin(), second.end());
  return first;
}

std::map<std::uint16_t, std::uint16_t> memory_of(
    const std::vector<std::uint16_t>& image) {
  std::map<std::uint16_t, std::uint16_t> memory;
  for (std::size_t address = 0; address < image.size(); ++address) {
    memory[static_cast<std::uint16_t>(address)] = image[address];
  }
  return memory;
}

rc::Gen<std::vector<std::uint16_t>> image_of_size(std::size_t low,
                                                  std::size_t high) {
  return rc::gen::mapcat(
      rc::gen::inRange(low, high + 1), [](std::size_t size) {
        return rc::gen::container<std::vector<std::uint16_t>>(
            size, rc::gen::arbitrary<std::uint16_t>());
      });
}

}  // namespace

TEST_CASE("the loader writes each word of a frame and gives its size") {
  rc::prop("memory == image, one loaded pulse with the size", [](
      const std::vector<std::uint8_t>& before, std::uint8_t gap) {
    const auto image = *image_of_size(0, max_words);
    const Run run = receive(join(noise(before), cek::frame(image)), gap);
    RC_ASSERT(run.memory == memory_of(image));
    RC_ASSERT(run.loaded_sizes ==
              std::vector<std::uint16_t>{
                  static_cast<std::uint16_t>(image.size())});
  });
}

TEST_CASE("the loader skips a frame that is too large, with its data") {
  rc::prop("only the frame after it loads", [](std::uint8_t gap) {
    const auto too_large = *image_of_size(max_words + 1, 3 * max_words);
    // A word of 'L' bytes in the large frame must not start a frame.
    auto skipped = too_large;
    skipped[0] = 0x4c4c;
    const auto image = *image_of_size(1, max_words);
    const Run run =
        receive(join(cek::frame(skipped), cek::frame(image)), gap);
    RC_ASSERT(run.memory == memory_of(image));
    RC_ASSERT(run.loaded_sizes ==
              std::vector<std::uint16_t>{
                  static_cast<std::uint16_t>(image.size())});
  });
}

namespace {

// Gives <bytes> to a new loader, each byte for one clock cycle, with <gap>
// cycles (modulo 4) between bytes.
Run receive(const std::vector<std::uint8_t>& bytes, std::uint8_t gap) {
  VerilatedContext context;
  Vimage_loader_tb loader{&context};
  Run run;
  const auto tick = [&] {
    loader.clk = 1;
    loader.eval();
    loader.clk = 0;
    loader.eval();
    if (loader.write_enable) {
      run.memory[loader.write_addr] = loader.write_data;
    }
    if (loader.loaded) {
      run.loaded_sizes.push_back(loader.image_size);
    }
  };
  loader.clk = 0;
  loader.byte_valid = 0;
  loader.eval();
  for (std::uint8_t byte : bytes) {
    loader.byte_valid = 1;
    loader.byte_data = byte;
    tick();
    loader.byte_valid = 0;
    for (int cycle = 0; cycle < gap % 4; ++cycle) {
      tick();
    }
  }
  tick();
  tick();
  return run;
}

}  // namespace
