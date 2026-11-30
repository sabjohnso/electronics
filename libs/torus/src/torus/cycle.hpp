#pragma once

// Brent's cycle search on the states x(0) = start, x(t + 1) = step(x(t)),
// in the order that gateware/cycle_detector uses.  It keeps one saved state
// and compares each new state with it.  The saved state is x(0) first, and
// then x(1), x(3), x(7), ..., x(2^k - 1): when the number of generations
// since the last save reaches a power of 2, the current state becomes the
// saved state.

#include <cstddef>

namespace torus {

struct Cycle {
  std::size_t generation;  // the first t at which x(t) is the saved state
  std::size_t period;      // the shortest period of the cycle
};

// The search for the cycle of the states from <start>.  It ends for each
// state space that is finite.
template <typename State, typename Step>
Cycle find_cycle(State start, Step step) {
  std::size_t power = 1;
  std::size_t period = 1;
  State saved = start;
  State state = step(start);
  std::size_t generation = 1;
  while (!(state == saved)) {
    if (period == power) {
      saved = state;
      power *= 2;
      period = 0;
    }
    state = step(state);
    ++period;
    ++generation;
  }
  return {generation, period};
}

}  // namespace torus
