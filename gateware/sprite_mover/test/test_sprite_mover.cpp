#include "Vsprite_mover_tb.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

// The values in sprite_mover_tb.v.
constexpr int area_width = 20;
constexpr int area_height = 16;
constexpr int size = 4;
constexpr int step = 3;
constexpr std::size_t period_cycles = 10;

// The moves that the tests look at.
constexpr std::size_t moves = 30;

struct Position {
  int x;
  int y;

  bool operator==(const Position&) const = default;
};

struct Window {
  int x0;
  int x1;
  int y0;
  int y1;

  bool operator==(const Window&) const = default;
};

// One move: the window that the mover starts, the new position, and the
// cycle of window_start.
struct Move {
  Window window;
  Position position;
  std::size_t cycle;
};

struct Run {
  std::vector<Move> moves;
  std::vector<std::size_t> done_cycles;
  bool start_while_busy;
  bool start_before_start;
  bool active_before_start;
  bool inactive_after_start;
};

std::vector<Position> reference_path();
Window bounding_box(const Position& before, const Position& after);
Run run(const std::vector<std::uint8_t>& done_delays);

}  // namespace

TEST_CASE("the square follows the path of the reference model") {
  rc::prop("path(mover) == path(reference)",
           [](std::vector<std::uint8_t> delays) {
             delays.push_back(0);
             const Run result = run(delays);
             RC_ASSERT(result.moves.size() == moves);
             const std::vector<Position> expected = reference_path();
             for (std::size_t i = 0; i < moves; ++i) {
               RC_ASSERT(result.moves[i].position == expected[i]);
             }
           });
}

TEST_CASE("each window is the bounding box of the old and the new square") {
  const Run result = run({0});
  REQUIRE(result.moves.size() == moves);
  Position before{0, 0};
  for (const Move& move : result.moves) {
    REQUIRE(move.window == bounding_box(before, move.position));
    before = move.position;
  }
}

TEST_CASE("the square stays inside the area") {
  for (const Position& position : reference_path()) {
    REQUIRE(position.x >= 0);
    REQUIRE(position.x + size <= area_width);
    REQUIRE(position.y >= 0);
    REQUIRE(position.y + size <= area_height);
  }
}

TEST_CASE("active is low before start, and high from start on") {
  const Run result = run({0});
  REQUIRE_FALSE(result.active_before_start);
  REQUIRE_FALSE(result.inactive_after_start);
}

TEST_CASE("a move waits for the previous window and then for one period") {
  rc::prop("no start while a window is busy; a period after each done",
           [](std::vector<std::uint8_t> delays) {
             delays.push_back(0);
             const Run result = run(delays);
             RC_ASSERT(result.moves.size() == moves);
             RC_ASSERT(!result.start_while_busy);
             RC_ASSERT(!result.start_before_start);
             for (std::size_t i = 1; i < result.moves.size(); ++i) {
               RC_ASSERT(result.moves[i].cycle - result.done_cycles[i - 1] >=
                         period_cycles);
             }
           });
}

namespace {

// The reference model: the square starts at (0, 0) and moves by +step on
// each axis.  When the next position on an axis is outside the area, the
// direction on that axis reverses before the move.
std::vector<Position> reference_path() {
  constexpr int max_x = area_width - size;
  constexpr int max_y = area_height - size;
  std::vector<Position> path;
  Position position{0, 0};
  int dx = step;
  int dy = step;
  for (std::size_t i = 0; i < moves; ++i) {
    if (position.x + dx < 0 || position.x + dx > max_x) dx = -dx;
    if (position.y + dy < 0 || position.y + dy > max_y) dy = -dy;
    position = {position.x + dx, position.y + dy};
    path.push_back(position);
  }
  return path;
}

Window bounding_box(const Position& before, const Position& after) {
  return {std::min(before.x, after.x), std::max(before.x, after.x) + size - 1,
          std::min(before.y, after.y), std::max(before.y, after.y) + size - 1};
}

// Pulses start in cycle 5.  After the n-th window_start, the test waits
// done_delays[n mod size] cycles and then pulses window_done, as a window
// writer does when it has sent the window.
Run run(const std::vector<std::uint8_t>& done_delays) {
  constexpr std::size_t start_cycle = 5;
  constexpr std::size_t cycle_limit = 100'000;
  VerilatedContext context;
  Vsprite_mover_tb mover{&context};
  Run result{{}, {}, false, false, false, false};
  bool busy = false;
  std::size_t done_at = 0;

  mover.clk = 0;
  mover.start = 0;
  mover.window_done = 0;
  mover.eval();
  for (std::size_t cycle = 0; result.moves.size() < moves && cycle < cycle_limit;
       ++cycle) {
    mover.start = cycle == start_cycle;
    mover.window_done = busy && cycle == done_at;
    mover.eval();
    if (cycle <= start_cycle) {
      result.active_before_start = result.active_before_start || mover.active;
    } else {
      result.inactive_after_start = result.inactive_after_start || !mover.active;
    }
    if (mover.window_done != 0) {
      busy = false;
      result.done_cycles.push_back(cycle);
    }
    if (mover.window_start != 0) {
      result.start_before_start =
          result.start_before_start || cycle <= start_cycle;
      result.start_while_busy = result.start_while_busy || busy;
      result.moves.push_back(
          {{mover.x0, mover.x1, mover.y0, mover.y1},
           {mover.sprite_x, mover.sprite_y},
           cycle});
      busy = true;
      done_at = cycle + 1 +
                done_delays[(result.moves.size() - 1) % done_delays.size()];
    }
    mover.clk = 1;
    mover.eval();
    mover.clk = 0;
    mover.eval();
  }
  return result;
}

}  // namespace
