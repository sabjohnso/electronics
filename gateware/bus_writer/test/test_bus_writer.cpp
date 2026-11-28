#include "Vbus_writer.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The most entries that the 4-bit index can select.
constexpr std::size_t capacity = 16;

// One register write: a 4-bit address and a byte.
struct Write {
  std::uint8_t address;
  std::uint8_t data;

  bool operator==(const Write&) const = default;
};

// What the bus shows during a run.
struct Run {
  std::vector<Write> writes;
  bool done_at_end;
  bool write_after_done;
};

Run run(const std::vector<Write>& table);

}  // namespace

namespace rc {

template <>
struct Arbitrary<Write> {
  static Gen<Write> arbitrary() {
    return gen::build<Write>(
        gen::set(&Write::address, gen::inRange<std::uint8_t>(0, 16)),
        gen::set(&Write::data));
  }
};

}  // namespace rc

TEST_CASE("the bus carries each entry of the table once, in order") {
  rc::prop("writes == the first 16 entries of the table",
           [](const std::vector<Write>& table) {
             const std::size_t count = std::min(table.size(), capacity);
             const std::vector<Write> expected(
                 table.begin(), table.begin() + static_cast<std::ptrdiff_t>(count));
             RC_ASSERT(run(table).writes == expected);
           });
}

TEST_CASE("after the last entry, the writer is done and writes nothing more") {
  rc::prop("done, and no write after done", [](const std::vector<Write>& table) {
    const Run result = run(table);
    RC_ASSERT(result.done_at_end);
    RC_ASSERT(!result.write_after_done);
  });
}

TEST_CASE("an empty table makes no write") {
  const Run result = run({});
  REQUIRE(result.writes.empty());
  REQUIRE(result.done_at_end);
}

namespace {

// Gives the writer the entries of <table> (entry n at index n, and no valid
// entry after the end), and records each write: a rising clock edge with
// chip select and data enable high.
Run run(const std::vector<Write>& table) {
  constexpr std::size_t cycles = 2 * capacity + 8;
  VerilatedContext context;
  Vbus_writer writer{&context};
  Run result{{}, false, false};

  writer.clk = 0;
  writer.eval();
  for (std::size_t cycle = 0; cycle < cycles; ++cycle) {
    const std::size_t index = writer.index;
    const bool valid = index < table.size();
    writer.entry_valid = valid;
    writer.entry_address = valid ? table[index].address : 0;
    writer.entry_data = valid ? table[index].data : 0;
    writer.eval();
    const bool done_before = writer.done != 0;
    if (writer.cs != 0 && writer.den != 0) {
      result.writes.push_back({writer.address, writer.data});
      result.write_after_done = result.write_after_done || done_before;
    }
    writer.clk = 1;
    writer.eval();
    writer.clk = 0;
    writer.eval();
  }
  result.done_at_end = writer.done != 0;
  return result;
}

}  // namespace
