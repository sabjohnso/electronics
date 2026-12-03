#include "Vorder_table_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <ostream>
#include <vector>

namespace {

// The size in order_table_tb.v.
constexpr std::size_t slots = 16;

// The operation codes of order_table.v.
enum Op : std::uint8_t { op_find = 0, op_insert = 1, op_update = 2, op_remove = 3 };

struct Entry {
  bool sell;
  std::uint16_t index;  // 13 bits
  std::uint32_t shares;

  bool operator==(const Entry&) const = default;
};

// The clock of an order_table_tb.
class Table {
 public:
  Table() {
    bench_.clk = 0;
    bench_.start = 0;
    bench_.eval();
  }

  // Runs one operation; the entry of <key> if FIND finds it.
  std::optional<Entry> run(Op op, std::uint64_t key, const Entry& entry = {}) {
    bench_.op = op;
    bench_.key = key;
    bench_.sell_in = entry.sell;
    bench_.index_in = entry.index;
    bench_.shares_in = entry.shares;
    bench_.start = 1;
    tick();
    bench_.start = 0;
    for (int cycle = 0; cycle < 10'000 && !bench_.done; ++cycle) {
      tick();
    }
    RC_ASSERT(bench_.done != 0);
    if (op != op_find || !bench_.found) {
      return std::nullopt;
    }
    return Entry{bench_.sell != 0, bench_.index, bench_.shares};
  }

 private:
  void tick() {
    bench_.clk = 1;
    bench_.eval();
    bench_.clk = 0;
    bench_.eval();
  }

  VerilatedContext context_;
  Vorder_table_tb bench_{&context_};
};

// One step of a test: an operation on a key from a small range, so that
// keys collide in the 16 slots.
struct Step {
  std::uint8_t kind;
  std::uint64_t key;
  Entry entry;
};

// RapidCheck shows a step as its operation, key and entry.
void showValue(const Step& s, std::ostream& out) {
  out << "{kind " << int{s.kind} << ", key " << s.key << ", sell "
      << s.entry.sell << ", index " << s.entry.index << ", shares "
      << s.entry.shares << "}";
}

rc::Gen<Step> step() {
  return rc::gen::build<Step>(
      rc::gen::set(&Step::kind, rc::gen::inRange<std::uint8_t>(0, 4)),
      rc::gen::set(&Step::key,
                   rc::gen::oneOf(rc::gen::inRange<std::uint64_t>(0, 40),
                                  rc::gen::map(rc::gen::inRange<std::uint64_t>(0, 40),
                                               [](std::uint64_t k) {
                                                 return k << 52;
                                               }))),
      rc::gen::set(&Step::entry,
                   rc::gen::build<Entry>(
                       rc::gen::set(&Entry::sell),
                       rc::gen::set(&Entry::index,
                                    rc::gen::inRange<std::uint16_t>(0, 8192)),
                       rc::gen::set(&Entry::shares))));
}

}  // namespace

TEST_CASE("the table finds what a map finds, after each operation") {
  rc::prop("find(table, k) == find(map, k)", [] {
    const auto steps = *rc::gen::container<std::vector<Step>>(step());
    Table table;
    std::map<std::uint64_t, Entry> model;
    for (const Step& s : steps) {
      const bool present = model.contains(s.key);
      switch (s.kind) {
        case op_insert:
          // The engine inserts only a new key, and keeps a slot empty.
          if (!present && model.size() + 1 < slots) {
            // The engine finds a key before it inserts it; sometimes a
            // find of another key comes between.
            if (s.entry.index % 3 != 0) {
              RC_ASSERT(!table.run(op_find, s.key).has_value());
            }
            if (s.entry.index % 3 == 2) {
              table.run(op_find, s.key + 1);
            }
            table.run(op_insert, s.key, s.entry);
            model[s.key] = s.entry;
          }
          break;
        case op_update:
          if (present) {
            table.run(op_update, s.key, s.entry);
            model[s.key].shares = s.entry.shares;
          }
          break;
        case op_remove:
          if (present) {
            table.run(op_remove, s.key);
            model.erase(s.key);
          }
          break;
        default:
          break;
      }
      const auto expected = model.contains(s.key)
                                ? std::optional{model.at(s.key)}
                                : std::nullopt;
      RC_ASSERT(table.run(op_find, s.key) == expected);
    }
    for (const auto& [key, entry] : model) {
      RC_ASSERT(table.run(op_find, key) == std::optional{entry});
    }
  });
}

TEST_CASE("a full chain wraps around the end of the table") {
  Table table;
  // The keys 15, 0x11f and 0x22f fold to slot 15 of 16, so the chain goes
  // on at the slots 0 and 1.
  table.run(op_insert, 15, {false, 1, 10});
  table.run(op_insert, 0x11f, {true, 2, 20});
  table.run(op_insert, 0x22f, {false, 3, 30});
  table.run(op_remove, 15);
  REQUIRE(table.run(op_find, 0x11f) == std::optional{Entry{true, 2, 20}});
  REQUIRE(table.run(op_find, 0x22f) == std::optional{Entry{false, 3, 30}});
  REQUIRE_FALSE(table.run(op_find, 15).has_value());
}
