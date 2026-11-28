#include "Vspi_tx.h"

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

std::vector<Word> words_of(const std::vector<Offer>& offers);
std::vector<Word> transmit(const std::vector<Offer>& offers);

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

TEST_CASE("a receiver gets each byte that the transmitter sends") {
  rc::prop("receive(transmit(words)) == words",
           [](const std::vector<Offer>& offers) {
             RC_ASSERT(transmit(offers) == words_of(offers));
           });
}

TEST_CASE("the first bit on the bus is the most significant bit") {
  REQUIRE(transmit({{{false, 0x80}, 0}}) == std::vector<Word>{{false, 0x80}});
  REQUIRE(transmit({{{true, 0x01}, 0}}) == std::vector<Word>{{true, 0x01}});
}

namespace {

// The clock of the transmitter, and a model receiver in SPI mode 0: it
// reads MOSI and D/C at each rising edge of SCK, most significant bit
// first.
class Bus {
 public:
  Bus() : transmitter_{&context_} {
    transmitter_.clk = 0;
    transmitter_.valid = 0;
    transmitter_.eval();
  }

  // Offers <word> until the transmitter accepts it.
  void send(const Word& word) {
    transmitter_.valid = 1;
    transmitter_.dc_in = word.data_flag;
    transmitter_.data = word.value;
    while (!transmitter_.ready) {
      tick();
    }
    tick();
    transmitter_.valid = 0;
  }

  void wait(unsigned cycles) {
    for (unsigned cycle = 0; cycle < cycles; ++cycle) {
      tick();
    }
  }

  // Runs the clock until the transmitter is idle again.
  void drain() {
    while (!transmitter_.ready) {
      tick();
    }
  }

  const std::vector<Word>& received() const { return received_; }

 private:
  void tick() {
    transmitter_.clk = 1;
    transmitter_.eval();
    sample();
    transmitter_.clk = 0;
    transmitter_.eval();
  }

  void sample() {
    const bool sck = transmitter_.sck != 0;
    if (sck && !previous_sck_) {
      shift_ = static_cast<std::uint8_t>((shift_ << 1) | transmitter_.mosi);
      if (++bits_ == 8) {
        received_.push_back({transmitter_.dc != 0, shift_});
        bits_ = 0;
      }
    }
    previous_sck_ = sck;
  }

  VerilatedContext context_;
  Vspi_tx transmitter_;
  bool previous_sck_ = false;
  std::uint8_t shift_ = 0;
  unsigned bits_ = 0;
  std::vector<Word> received_;
};

std::vector<Word> words_of(const std::vector<Offer>& offers) {
  std::vector<Word> words;
  for (const Offer& offer : offers) {
    words.push_back(offer.word);
  }
  return words;
}

std::vector<Word> transmit(const std::vector<Offer>& offers) {
  Bus bus;
  for (const Offer& offer : offers) {
    bus.wait(offer.wait_cycles);
    bus.send(offer.word);
  }
  bus.drain();
  return bus.received();
}

}  // namespace
