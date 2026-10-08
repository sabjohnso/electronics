#include <tfmini/link_monitor.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <chrono>
#include <cstddef>
#include <optional>
#include <utility>
#include <ostream>
#include <vector>

using namespace std::chrono_literals;
using std::chrono::microseconds;
using tfmini::LinkEvent;

namespace tfmini {

inline std::ostream& operator<<(std::ostream& os, LinkEvent e) {
  switch (e) {
    case LinkEvent::silent: return os << "silent";
    case LinkEvent::garbled: return os << "garbled";
    case LinkEvent::recovered: return os << "recovered";
  }
  return os;
}

}  // namespace tfmini

namespace {

constexpr microseconds kTimeout = 1s;

// What the read loop tells the monitor after one UART read.
struct Observation {
  microseconds gap;  // time since the previous observation
  std::size_t bytes;
  std::size_t measurements;
};

using Events = std::vector<LinkEvent>;

Events run(const std::vector<Observation>& observations) {
  microseconds now = 0us;
  tfmini::LinkMonitor monitor(kTimeout, now);
  Events events;
  for (const auto& o : observations) {
    now += o.gap;
    if (const auto e = monitor.observe(now, o.bytes, o.measurements)) {
      events.push_back(*e);
    }
  }
  return events;
}

// Like run(), but tags each event with the index of the observation that
// produced it.
std::vector<std::pair<std::size_t, LinkEvent>> run_indexed(
    const std::vector<Observation>& observations) {
  microseconds now = 0us;
  tfmini::LinkMonitor monitor(kTimeout, now);
  std::vector<std::pair<std::size_t, LinkEvent>> events;
  for (std::size_t i = 0; i < observations.size(); ++i) {
    now += observations[i].gap;
    if (const auto e = monitor.observe(now, observations[i].bytes,
                                       observations[i].measurements)) {
      events.emplace_back(i, *e);
    }
  }
  return events;
}

// The index of the first observation more than one timeout after the
// start, if there is one.
std::optional<std::size_t> first_past_timeout(
    const std::vector<Observation>& observations) {
  microseconds elapsed = 0us;
  for (std::size_t i = 0; i < observations.size(); ++i) {
    elapsed += observations[i].gap;
    if (elapsed > kTimeout) {
      return i;
    }
  }
  return std::nullopt;
}

// Observations that all carry `bytes` bytes and no measurement.
rc::Gen<std::vector<Observation>> without_measurements(std::size_t bytes) {
  return rc::gen::container<std::vector<Observation>>(rc::gen::map(
      rc::gen::inRange<long>(0, 600'000), [bytes](long gap_us) {
        return Observation{microseconds{gap_us}, bytes, 0};
      }));
}

// A UART read: silence, noise, or bytes carrying some measurements.
rc::Gen<Observation> observations() {
  return rc::gen::mapcat(
      rc::gen::tuple(rc::gen::inRange<long>(0, 2'000'000),
                     rc::gen::inRange<std::size_t>(0, 65)),
      [](const auto& t) {
        const auto& [gap_us, bytes] = t;
        return rc::gen::map(
            rc::gen::inRange<std::size_t>(0, bytes / 9 + 1),
            [gap_us, bytes](std::size_t measurements) {
              return Observation{microseconds{gap_us}, bytes, measurements};
            });
      });
}

bool is_fault(LinkEvent e) { return e != LinkEvent::recovered; }

}  // namespace

TEST_CASE("a steady 10 Hz stream reports nothing") {
  REQUIRE(run(std::vector<Observation>(50, {100ms, 9, 1})).empty());
}

TEST_CASE("no bytes for longer than the timeout reports silent once") {
  REQUIRE(run({{100ms, 9, 1}, {600ms, 0, 0}, {600ms, 0, 0}, {600ms, 0, 0}}) ==
          Events{LinkEvent::silent});
}

TEST_CASE("bytes without valid frames for longer than the timeout report "
          "garbled") {
  REQUIRE(run({{100ms, 9, 1}, {600ms, 30, 0}, {600ms, 30, 0}}) ==
          Events{LinkEvent::garbled});
}

TEST_CASE("a sensor that never speaks is reported silent after the timeout") {
  REQUIRE(run({{900ms, 0, 0}}).empty());
  REQUIRE(run({{1100ms, 0, 0}}) == Events{LinkEvent::silent});
}

TEST_CASE("exactly one timeout without data is not yet a fault") {
  REQUIRE(run({{1000ms, 0, 0}}).empty());
  REQUIRE(run({{1000ms, 30, 0}}).empty());
}

TEST_CASE("noise that stops reports silent after garbled") {
  REQUIRE(run({{600ms, 30, 0}, {600ms, 30, 0}, {1100ms, 0, 0}}) ==
          Events{LinkEvent::garbled, LinkEvent::silent});
}

TEST_CASE("a measurement after a fault reports recovered") {
  REQUIRE(run({{1100ms, 0, 0}, {100ms, 9, 1}, {100ms, 9, 1}}) ==
          Events{LinkEvent::silent, LinkEvent::recovered});
}

TEST_CASE("silence that turns into noise reports garbled at once") {
  REQUIRE(run({{1100ms, 0, 0}, {100ms, 30, 0}}) ==
          Events{LinkEvent::silent, LinkEvent::garbled});
}

TEST_CASE("link monitor properties") {
  rc::prop("silence is reported once, at the first read past the timeout",
           [] {
             const auto silence = *without_measurements(0);
             const auto expected = first_past_timeout(silence);
             const auto events = run_indexed(silence);
             if (expected) {
               RC_ASSERT(events.size() == 1u);
               RC_ASSERT(events.front().first == *expected);
               RC_ASSERT(events.front().second == LinkEvent::silent);
             } else {
               RC_ASSERT(events.empty());
             }
           });

  rc::prop("noise is reported once, at the first read past the timeout", [] {
    const auto noise = *without_measurements(30);
    const auto expected = first_past_timeout(noise);
    const auto events = run_indexed(noise);
    if (expected) {
      RC_ASSERT(events.size() == 1u);
      RC_ASSERT(events.front().first == *expected);
      RC_ASSERT(events.front().second == LinkEvent::garbled);
    } else {
      RC_ASSERT(events.empty());
    }
  });

  rc::prop("recovered only ever follows a fault", [] {
    const Events events =
        run(*rc::gen::container<std::vector<Observation>>(observations()));
    for (std::size_t i = 0; i < events.size(); ++i) {
      if (events[i] == LinkEvent::recovered) {
        RC_ASSERT(i != std::size_t{0} && is_fault(events[i - 1]));
      }
    }
  });

  rc::prop("a fault is never reported twice in a row", [] {
    const Events events =
        run(*rc::gen::container<std::vector<Observation>>(observations()));
    for (std::size_t i = 1; i < events.size(); ++i) {
      RC_ASSERT(events[i] != events[i - 1]);
    }
  });

  rc::prop("a measurement reports recovered exactly when the link was faulty", [] {
    const auto history =
        *rc::gen::container<std::vector<Observation>>(observations());
    const auto bytes = *rc::gen::inRange<std::size_t>(9, 65);
    const Observation last{
        microseconds{*rc::gen::inRange<long>(0, 2'000'000)}, bytes,
        *rc::gen::inRange<std::size_t>(1, bytes / 9 + 1)};
    std::vector<Observation> all = history;
    all.push_back(last);
    const Events before = run(history);
    const Events after = run(all);
    // Computed outside RC_ASSERT, whose overloaded || does not
    // short-circuit.
    const bool was_faulty =
        !before.empty() && before.back() != LinkEvent::recovered;
    const bool reported_recovery =
        after.size() == before.size() + 1 &&
        after.back() == LinkEvent::recovered;
    const bool unchanged = after.size() == before.size();
    const bool expected_outcome = was_faulty ? reported_recovery : unchanged;
    RC_ASSERT(expected_outcome);
  });
}
