#include "Vdisplay_spi.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <vector>

namespace {

// One byte on the bus, with the level of the D/C line.
struct Word {
  bool data_flag;
  std::uint8_t value;

  bool operator==(const Word&) const = default;
};

// A byte to send, and the clock cycles that the sender waits before it
// offers the byte.
struct Offer {
  Word word;
  std::uint8_t wait_cycles;
};

// The clock cycles after the start with a high chip select.
constexpr unsigned select_delay = 16;

// What the display sees during a run.
struct Run {
  std::vector<Word> received;
  bool chip_select_low_at_start;  // in one of the first select_delay cycles
  bool chip_select_high_later;    // in some cycle after them
};

Run transmit(const std::vector<Offer>& offers);

std::vector<Word> words_of(const std::vector<Offer>& offers) {
  std::vector<Word> words;
  for (const Offer& offer : offers) {
    words.push_back(offer.word);
  }
  return words;
}

}  // namespace

namespace rc {

template <>
struct Arbitrary<Word> {
  static Gen<Word> arbitrary() {
    return gen::build<Word>(gen::set(&Word::data_flag),
                            gen::set(&Word::value));
  }
};

template <>
struct Arbitrary<Offer> {
  static Gen<Offer> arbitrary() {
    return gen::build<Offer>(gen::set(&Offer::word),
                             gen::set(&Offer::wait_cycles,
                                      gen::inRange<std::uint8_t>(0, 20)));
  }
};

}  // namespace rc

TEST_CASE("the display gets each byte with its D/C level") {
  rc::prop("receive(display_spi(words)) == words",
           [](const std::vector<Offer>& offers) {
             RC_ASSERT(transmit(offers).received == words_of(offers));
           });
}

TEST_CASE("chip select is high in the first cycles after the start") {
  rc::prop("cs_n is high in each of the first select_delay cycles",
           [](const std::vector<Offer>& offers) {
             RC_ASSERT(!transmit(offers).chip_select_low_at_start);
           });
}

TEST_CASE("chip select stays low after the first cycles") {
  rc::prop("cs_n is low in each cycle after the first select_delay cycles",
           [](const std::vector<Offer>& offers) {
             RC_ASSERT(!transmit(offers).chip_select_high_later);
           });
}

namespace {

// The clock of the bus, and a model display in SPI mode 0: it reads MOSI
// and D/C at each rising edge of SCK, most significant bit first, while
// cs_n is low.  As the ILI9341, it starts a new byte when cs_n is high.
class Display {
 public:
  Display() : bus_{&context_} {
    bus_.clk = 0;
    bus_.valid = 0;
    bus_.eval();
    check_chip_select();
  }

  // Offers <word> until the bus accepts it.
  void send(const Word& word) {
    bus_.valid = 1;
    bus_.dc_in = word.data_flag;
    bus_.data = word.value;
    while (!bus_.ready) {
      tick();
    }
    tick();
    bus_.valid = 0;
  }

  void wait(unsigned cycles) {
    for (unsigned cycle = 0; cycle < cycles; ++cycle) {
      tick();
    }
  }

  // Runs the clock until the bus is idle again, and at least until the end
  // of the first select_delay cycles.
  void drain() {
    while (!bus_.ready || cycles_ < select_delay) {
      tick();
    }
  }

  Run result() const {
    return {received_, chip_select_low_at_start_, chip_select_high_later_};
  }

 private:
  void tick() {
    ++cycles_;
    bus_.clk = 1;
    bus_.eval();
    sample();
    bus_.clk = 0;
    bus_.eval();
    check_chip_select();
  }

  void check_chip_select() {
    const bool high = bus_.cs_n != 0;
    if (cycles_ < select_delay) {
      chip_select_low_at_start_ = chip_select_low_at_start_ || !high;
    } else {
      chip_select_high_later_ = chip_select_high_later_ || high;
    }
    if (high) {
      bits_ = 0;
    }
  }

  void sample() {
    const bool sck = bus_.sck != 0;
    if (sck && !previous_sck_ && bus_.cs_n == 0) {
      shift_ = static_cast<std::uint8_t>((shift_ << 1) | bus_.mosi);
      if (++bits_ == 8) {
        received_.push_back({bus_.dc != 0, shift_});
        bits_ = 0;
      }
    }
    previous_sck_ = sck;
  }

  VerilatedContext context_;
  Vdisplay_spi bus_;
  bool previous_sck_ = false;
  unsigned cycles_ = 0;  // clock cycles since the start
  bool chip_select_low_at_start_ = false;
  bool chip_select_high_later_ = false;
  std::uint8_t shift_ = 0;
  unsigned bits_ = 0;
  std::vector<Word> received_;
};

Run transmit(const std::vector<Offer>& offers) {
  Display display;
  for (const Offer& offer : offers) {
    display.wait(offer.wait_cycles);
    display.send(offer.word);
  }
  display.drain();
  return display.result();
}

}  // namespace

TEST_CASE("the bus becomes ready without an offer") {
  Display display;
  display.drain();
  REQUIRE(display.result().received.empty());
}
