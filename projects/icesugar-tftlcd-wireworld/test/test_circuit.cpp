// The behaviour of the start circuit in circuit.txt, with libs/wireworld.

#include <wireworld/grid.hpp>
#include <wireworld/text.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

// The generations that the tests watch.
constexpr std::size_t generations = 400;

// An electron needs this many generations from an input probe of a gate to
// its output probe.
constexpr std::size_t gate_delay = 22;

struct Probe {
  std::size_t x;
  std::size_t y;
};

// The probes: on the wires after the two diodes, on the two inputs and the
// output of each gate.
constexpr Probe after_forward_diode{50, 3};
constexpr Probe after_backward_diode{50, 10};
constexpr Probe or_input_a{28, 32};
constexpr Probe or_input_b{28, 36};
constexpr Probe or_output{50, 34};
constexpr Probe xor_input_a{28, 61};
constexpr Probe xor_input_b{28, 67};
constexpr Probe xor_output{50, 64};

std::optional<wireworld::Grid> circuit() {
  std::ifstream file{CIRCUIT_FILE};
  std::stringstream text;
  text << file.rdbuf();
  return wireworld::parse(text.str());
}

wireworld::Grid steps(wireworld::Grid grid, std::size_t count) {
  for (std::size_t generation = 0; generation < count; ++generation) {
    grid = wireworld::step(grid);
  }
  return grid;
}

// The grids of the generations 1 to <generations>, computed once.
const std::vector<wireworld::Grid>& history() {
  static const std::vector<wireworld::Grid> grids = [] {
    std::vector<wireworld::Grid> result;
    wireworld::Grid grid = *circuit();
    for (std::size_t generation = 1; generation <= generations; ++generation) {
      grid = wireworld::step(grid);
      result.push_back(grid);
    }
    return result;
  }();
  return grids;
}

// The generations (from 1) in which <probe> is an electron head.
std::set<std::size_t> heads_at(Probe probe) {
  std::set<std::size_t> times;
  for (std::size_t index = 0; index < history().size(); ++index) {
    if (history()[index].at(probe.x, probe.y) == wireworld::Cell::head) {
      times.insert(index + 1);
    }
  }
  return times;
}

// <times> + gate_delay, for the times that stay in the watched generations.
std::set<std::size_t> delayed(const std::set<std::size_t>& times) {
  std::set<std::size_t> result;
  for (std::size_t time : times) {
    if (time + gate_delay <= generations) {
      result.insert(time + gate_delay);
    }
  }
  return result;
}

std::set<std::size_t> either(const std::set<std::size_t>& a,
                             const std::set<std::size_t>& b) {
  std::set<std::size_t> result;
  std::set_union(a.begin(), a.end(), b.begin(), b.end(),
                 std::inserter(result, result.begin()));
  return result;
}

std::set<std::size_t> only_one(const std::set<std::size_t>& a,
                               const std::set<std::size_t>& b) {
  std::set<std::size_t> result;
  std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(),
                                std::inserter(result, result.begin()));
  return result;
}

std::set<std::size_t> both(const std::set<std::size_t>& a,
                           const std::set<std::size_t>& b) {
  std::set<std::size_t> result;
  std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
                        std::inserter(result, result.begin()));
  return result;
}

std::vector<std::size_t> gaps(const std::set<std::size_t>& times) {
  std::vector<std::size_t> result;
  std::adjacent_difference(times.begin(), times.end(),
                           std::back_inserter(result));
  result.erase(result.begin());
  return result;
}

}  // namespace

TEST_CASE("the circuit has 60 x 80 cells") {
  const std::optional<wireworld::Grid> grid = circuit();
  REQUIRE(grid.has_value());
  REQUIRE(grid->width() == 60);
  REQUIRE(grid->height() == 80);
}

TEST_CASE("the forward diode passes an electron each 12 generations") {
  const std::set<std::size_t> times = heads_at(after_forward_diode);
  REQUIRE(times.size() > 10);
  for (std::size_t gap : gaps(times)) {
    REQUIRE(gap == 12);
  }
}

TEST_CASE("the backward diode stops each electron") {
  REQUIRE(heads_at(after_backward_diode).empty());
}

TEST_CASE("the OR gate gives one electron for each input electron or pair") {
  const std::set<std::size_t> a = heads_at(or_input_a);
  const std::set<std::size_t> b = heads_at(or_input_b);
  REQUIRE_FALSE(both(a, b).empty());
  REQUIRE(heads_at(or_output) == delayed(either(a, b)));
}

TEST_CASE("the exclusive-or gate gives an electron for one input electron") {
  const std::set<std::size_t> a = heads_at(xor_input_a);
  const std::set<std::size_t> b = heads_at(xor_input_b);
  REQUIRE_FALSE(both(a, b).empty());
  REQUIRE(heads_at(xor_output) == delayed(only_one(a, b)));
}

TEST_CASE("from generation 42 the circuit repeats each 36 generations") {
  const wireworld::Grid start = steps(*circuit(), 42);
  REQUIRE(steps(start, 36) == start);
  REQUIRE_FALSE(steps(start, 12) == start);
  REQUIRE_FALSE(steps(start, 18) == start);
}
