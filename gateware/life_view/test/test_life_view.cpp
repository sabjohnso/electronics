#include "Vlife_view_tb.h"
#include "generators.hpp"

#include <life/grid.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace {

// The sizes in life_view_tb.v.
constexpr std::size_t columns = 4;
constexpr std::size_t rows = 3;
constexpr std::size_t cell_pixels = 4;
constexpr std::size_t width = columns * cell_pixels;
constexpr std::size_t height = rows * cell_pixels;

// The colours of life_view.
constexpr std::uint16_t live_colour = 0xffff;
constexpr std::uint16_t dead_colour = 0x0010;

constexpr std::uint8_t memory_write = 0x2c;
constexpr std::size_t cycle_limit = 1'000'000;

// The frame that the display must show for <grid>, row by row.
std::vector<std::uint16_t> image_of(const life::Grid& grid) {
  std::vector<std::uint16_t> image;
  for (std::size_t y = 0; y < height; ++y) {
    for (std::size_t x = 0; x < width; ++x) {
      image.push_back(grid.alive(x / cell_pixels, y / cell_pixels)
                          ? live_colour
                          : dead_colour);
    }
  }
  return image;
}

// The clock of a life_view_tb, with a model display: it reads MOSI and D/C
// at each rising edge of SCK while cs_n is low, and keeps the data bytes
// after the last memory write command.
class Display {
 public:
  Display() {
    bench_.clk = 0;
    bench_.load_we = 0;
    bench_.eval();
  }

  void load(const life::Grid& grid) {
    for (std::size_t y = 0; y < rows; ++y) {
      for (std::size_t x = 0; x < columns; ++x) {
        bench_.load_we = 1;
        bench_.load_addr = static_cast<std::uint8_t>(y * columns + x);
        bench_.load_data = grid.alive(x, y);
        tick();
      }
    }
    bench_.load_we = 0;
  }

  // The pixels of the first frame, or nothing if it does not end.
  std::optional<std::vector<std::uint16_t>> frame() {
    for (std::size_t cycle = 0; cycle < cycle_limit; ++cycle) {
      tick();
      if (bench_.frame_done) {
        // Let the bus send the last byte.
        for (int drain = 0; drain < 64; ++drain) {
          tick();
        }
        return pixels();
      }
    }
    return std::nullopt;
  }

 private:
  std::vector<std::uint16_t> pixels() const {
    std::vector<std::uint16_t> result;
    for (std::size_t i = 0; i + 1 < pixel_bytes_.size(); i += 2) {
      result.push_back(static_cast<std::uint16_t>((pixel_bytes_[i] << 8) |
                                                  pixel_bytes_[i + 1]));
    }
    return result;
  }

  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
    const bool sck = bench_.sck != 0;
    if (sck && !previous_sck_ && bench_.cs_n == 0) {
      shift_ = static_cast<std::uint8_t>((shift_ << 1) | bench_.mosi);
      if (++bits_ == 8) {
        received(bench_.dc != 0, shift_);
        bits_ = 0;
      }
    }
    previous_sck_ = sck;
  }

  void received(bool is_data, std::uint8_t byte) {
    if (!is_data) {
      in_memory_write_ = byte == memory_write;
      pixel_bytes_.clear();
    } else if (in_memory_write_) {
      pixel_bytes_.push_back(byte);
    }
  }

  VerilatedContext context_;
  Vlife_view_tb bench_{&context_};
  bool previous_sck_ = false;
  std::uint8_t shift_ = 0;
  int bits_ = 0;
  bool in_memory_write_ = false;
  std::vector<std::uint8_t> pixel_bytes_;
};

}  // namespace

TEST_CASE("the display shows each cell as a block of pixels") {
  rc::prop("frame == image(grid)", [] {
    const life::Grid grid = *life::test::grid_of_size(columns, rows);
    Display display;
    display.load(grid);
    RC_ASSERT(display.frame() == std::optional{image_of(grid)});
  });
}
