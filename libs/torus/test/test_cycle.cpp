#include <torus/cycle.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace {

// A function on the states 0 to size - 1, as a table.
struct Function {
  std::vector<std::size_t> next;

  std::size_t operator()(std::size_t state) const { return next[state]; }
};

rc::Gen<Function> function() {
  return rc::gen::mapcat(rc::gen::inRange<std::size_t>(1, 40), [](std::size_t size) {
    return rc::gen::map(
        rc::gen::container<std::vector<std::size_t>>(
            size, rc::gen::inRange<std::size_t>(0, size)),
        [](std::vector<std::size_t> next) { return Function{std::move(next)}; });
  });
}

// The start of the cycle and its period, from the first visit of each
// state: the reference for the laws.
struct Orbit {
  std::size_t start;
  std::size_t period;
};

Orbit direct_search(const Function& f, std::size_t first) {
  std::vector<std::size_t> visited(f.next.size(), f.next.size() + 1);
  std::size_t state = first;
  for (std::size_t generation = 0;; ++generation) {
    if (visited[state] <= f.next.size()) {
      return {visited[state], generation - visited[state]};
    }
    visited[state] = generation;
    state = f(state);
  }
}

std::size_t state_at(const Function& f, std::size_t first,
                     std::size_t generation) {
  std::size_t state = first;
  for (std::size_t step = 0; step < generation; ++step) {
    state = f(state);
  }
  return state;
}

}  // namespace

TEST_CASE("find_cycle gives the shortest period") {
  rc::prop("find_cycle(f, x).period == period of the orbit", [] {
    const Function f = *function();
    const auto first = *rc::gen::inRange<std::size_t>(0, f.next.size());
    RC_ASSERT(torus::find_cycle(first, f).period ==
              direct_search(f, first).period);
  });
}

TEST_CASE("find_cycle stops at a state of the cycle that repeats") {
  rc::prop("x(t) == x(t - period) and t - period >= start", [] {
    const Function f = *function();
    const auto first = *rc::gen::inRange<std::size_t>(0, f.next.size());
    const torus::Cycle found = torus::find_cycle(first, f);
    const Orbit orbit = direct_search(f, first);
    RC_ASSERT(found.generation >= orbit.start + found.period);
    RC_ASSERT(state_at(f, first, found.generation) ==
              state_at(f, first, found.generation - found.period));
  });
}

TEST_CASE("find_cycle stops within Brent's bound") {
  rc::prop("t <= 2 max(start, period) + period", [] {
    const Function f = *function();
    const auto first = *rc::gen::inRange<std::size_t>(0, f.next.size());
    const Orbit orbit = direct_search(f, first);
    RC_ASSERT(torus::find_cycle(first, f).generation <=
              2 * std::max(orbit.start, orbit.period) + orbit.period);
  });
}

TEST_CASE("find_cycle saves the states at the generations 2^k - 1") {
  // 0 -> 1 -> ... -> 5 -> 2: the cycle 2, 3, 4, 5 starts at generation 2.
  const Function f{{1, 2, 3, 4, 5, 2}};
  const torus::Cycle found = torus::find_cycle(std::size_t{0}, f);
  // The saves are x(0), x(1), x(3), x(7), ...; x(7) repeats x(3).
  REQUIRE(found.period == 4);
  REQUIRE(found.generation == 7);
}
