#include "Vspi_master_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The value in spi_master_tb.v.
constexpr std::size_t half_cycles = 3;

// One transfer: the byte that the master sends, the byte that the slave
// sends back at the same time, and the clock cycles before the offer.
struct Exchange {
  std::uint8_t to_slave;
  std::uint8_t to_master;
  std::uint8_t wait_cycles;
};

// What a run shows.
struct Run {
  std::vector<std::uint8_t> master_received;
  std::vector<std::uint8_t> slave_received;
  std::vector<std::size_t> sck_phases;  // cycles between two SCK edges
  bool sck_high_when_idle;
};

Run transfer(const std::vector<Exchange>& exchanges);

std::vector<std::uint8_t> to_slave_of(const std::vector<Exchange>& list) {
  std::vector<std::uint8_t> bytes;
  for (const Exchange& exchange : list) {
    bytes.push_back(exchange.to_slave);
  }
  return bytes;
}

std::vector<std::uint8_t> to_master_of(const std::vector<Exchange>& list) {
  std::vector<std::uint8_t> bytes;
  for (const Exchange& exchange : list) {
    bytes.push_back(exchange.to_master);
  }
  return bytes;
}

}  // namespace

namespace rc {

template <>
struct Arbitrary<Exchange> {
  static Gen<Exchange> arbitrary() {
    return gen::build<Exchange>(
        gen::set(&Exchange::to_slave), gen::set(&Exchange::to_master),
        gen::set(&Exchange::wait_cycles, gen::inRange<std::uint8_t>(0, 20)));
  }
};

}  // namespace rc

TEST_CASE("the master and the slave each receive the bytes of the other") {
  rc::prop("exchange(a, b) gives b to the master and a to the slave",
           [](const std::vector<Exchange>& exchanges) {
             const Run run = transfer(exchanges);
             RC_ASSERT(run.slave_received == to_slave_of(exchanges));
             RC_ASSERT(run.master_received == to_master_of(exchanges));
           });
}

TEST_CASE("each SCK phase lasts at least HALF_CYCLES clock cycles") {
  rc::prop("min(phase) >= HALF_CYCLES, and SCK is low when idle",
           [](const std::vector<Exchange>& exchanges) {
             const Run run = transfer(exchanges);
             RC_ASSERT(!run.sck_high_when_idle);
             RC_ASSERT(std::ranges::all_of(
                 run.sck_phases,
                 [](std::size_t phase) { return phase >= half_cycles; }));
           });
}

namespace {

// A slave in SPI mode 0.  It reads MOSI at each rising edge of SCK, most
// significant bit first.  It sets MISO to the first bit of a byte before
// the byte, and to each next bit at each falling edge of SCK.
class Slave {
 public:
  explicit Slave(std::vector<std::uint8_t> replies)
      : replies_{std::move(replies)} {}

  bool miso() const {
    if (reply_index_ >= replies_.size()) {
      return false;
    }
    return ((replies_[reply_index_] >> out_bit_) & 1) != 0;
  }

  void rising_edge(bool mosi) {
    in_shift_ = static_cast<std::uint8_t>((in_shift_ << 1) | (mosi ? 1 : 0));
    if (++in_bits_ == 8) {
      received_.push_back(in_shift_);
    }
  }

  void falling_edge() {
    if (in_bits_ == 8) {
      in_bits_ = 0;
      ++reply_index_;
      out_bit_ = 7;
    } else if (out_bit_ > 0) {
      --out_bit_;
    }
  }

  std::vector<std::uint8_t> received() const { return received_; }

 private:
  std::vector<std::uint8_t> replies_;
  std::size_t reply_index_ = 0;
  int out_bit_ = 7;
  std::uint8_t in_shift_ = 0;
  int in_bits_ = 0;
  std::vector<std::uint8_t> received_;
};

// The clock of a spi_master_tb that talks to a Slave.
class Bus {
 public:
  explicit Bus(const std::vector<Exchange>& exchanges)
      : master_{&context_}, slave_{to_master_of(exchanges)} {
    master_.clk = 0;
    master_.valid = 0;
    master_.miso = slave_.miso();
    master_.eval();
  }

  void wait(std::size_t cycles) {
    for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
      tick();
    }
  }

  // Offers <value> until the master accepts it.
  void send(std::uint8_t value) {
    master_.valid = 1;
    master_.data = value;
    master_.eval();
    while (!master_.ready) {
      tick();
    }
    tick();
    master_.valid = 0;
  }

  // Runs the clock until the master is idle again, and checks SCK while it
  // is idle.
  void drain() {
    while (!master_.ready) {
      tick();
    }
    for (std::size_t cycle = 0; cycle < 4 * half_cycles; ++cycle) {
      sck_high_when_idle_ = sck_high_when_idle_ || master_.sck != 0;
      tick();
    }
  }

  Run result() const {
    std::vector<std::size_t> phases;
    for (std::size_t i = 1; i < edge_cycles_.size(); ++i) {
      phases.push_back(edge_cycles_[i] - edge_cycles_[i - 1]);
    }
    return {master_received_, slave_.received(), phases,
            sck_high_when_idle_};
  }

 private:
  void tick() {
    master_.clk = 1;
    master_.eval();
    if (master_.received_valid) {
      master_received_.push_back(master_.received);
    }
    master_.clk = 0;
    master_.eval();

    ++cycle_;
    const bool sck = master_.sck != 0;
    if (sck != previous_sck_) {
      edge_cycles_.push_back(cycle_);
      if (sck) {
        slave_.rising_edge(master_.mosi != 0);
      } else {
        slave_.falling_edge();
      }
    }
    previous_sck_ = sck;
    master_.miso = slave_.miso();
    master_.eval();
  }

  VerilatedContext context_;
  Vspi_master_tb master_;
  Slave slave_;
  bool previous_sck_ = false;
  bool sck_high_when_idle_ = false;
  std::size_t cycle_ = 0;
  std::vector<std::size_t> edge_cycles_;  // the cycle of each SCK edge
  std::vector<std::uint8_t> master_received_;
};

Run transfer(const std::vector<Exchange>& exchanges) {
  Bus bus{exchanges};
  for (const Exchange& exchange : exchanges) {
    bus.wait(exchange.wait_cycles);
    bus.send(exchange.to_slave);
  }
  bus.drain();
  return bus.result();
}

}  // namespace
