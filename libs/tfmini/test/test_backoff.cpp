#include <tfmini/backoff.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <algorithm>
#include <chrono>
#include <vector>

using std::chrono::milliseconds;

namespace {

rc::Gen<tfmini::BackoffPolicy> policies() {
  return rc::gen::mapcat(
      rc::gen::inRange<long>(1, 1001), [](long initial_ms) {
        return rc::gen::map(
            rc::gen::tuple(rc::gen::inRange<unsigned>(1, 5),
                           rc::gen::inRange<long>(initial_ms, 60001)),
            [initial_ms](const auto& t) {
              const auto& [factor, cap_ms] = t;
              return tfmini::BackoffPolicy{.initial = milliseconds{initial_ms},
                                           .factor = factor,
                                           .cap = milliseconds{cap_ms}};
            });
      });
}

// Policies far beyond the firmware's: a delay already near a large cap,
// multiplied by a huge factor, exceeds a 64-bit count of milliseconds
// (2^63) unless the code guards against it.
rc::Gen<tfmini::BackoffPolicy> extreme_policies() {
  return rc::gen::map(
      rc::gen::tuple(rc::gen::inRange<long>(1L << 40, 1L << 45),
                     rc::gen::inRange<unsigned>(1u << 20, ~0u),
                     rc::gen::inRange<long>(1L << 46, 1L << 50)),
      [](const auto& t) {
        const auto& [initial_ms, factor, cap_ms] = t;
        return tfmini::BackoffPolicy{.initial = milliseconds{initial_ms},
                                     .factor = factor,
                                     .cap = milliseconds{cap_ms}};
      });
}

}  // namespace

TEST_CASE("the firmware's schedule doubles from 100 ms to a 5 s cap") {
  const tfmini::BackoffPolicy policy{
      .initial = milliseconds{100}, .factor = 2, .cap = milliseconds{5000}};
  std::vector<milliseconds> delays;
  for (unsigned attempt = 0; attempt < 8; ++attempt) {
    delays.push_back(tfmini::retry_delay(policy, attempt));
  }
  REQUIRE(delays == std::vector<milliseconds>{
                        milliseconds{100}, milliseconds{200}, milliseconds{400},
                        milliseconds{800}, milliseconds{1600},
                        milliseconds{3200}, milliseconds{5000},
                        milliseconds{5000}});
}

TEST_CASE("backoff properties") {
  rc::prop("the first delay is the initial delay", [] {
    const auto policy = *policies();
    RC_ASSERT(tfmini::retry_delay(policy, 0) == policy.initial);
  });

  rc::prop("each delay is the previous one times the factor, capped", [] {
    const auto policy = *policies();
    const auto attempt = *rc::gen::inRange<unsigned>(0, 40);
    const auto previous = tfmini::retry_delay(policy, attempt);
    RC_ASSERT(tfmini::retry_delay(policy, attempt + 1) ==
              std::min(policy.cap, previous * policy.factor));
  });

  rc::prop("no delay exceeds the cap, however many attempts", [] {
    const auto policy = *policies();
    const auto attempt = *rc::gen::arbitrary<unsigned>();
    RC_ASSERT(tfmini::retry_delay(policy, attempt) <= policy.cap);
  });

  rc::prop("delays never decrease", [] {
    const auto policy = *policies();
    const auto attempt = *rc::gen::inRange<unsigned>(0, 40);
    RC_ASSERT(tfmini::retry_delay(policy, attempt) <=
              tfmini::retry_delay(policy, attempt + 1));
  });

  rc::prop("extreme policies stay between the initial delay and the cap", [] {
    const auto policy = *extreme_policies();
    const auto attempt = *rc::gen::inRange<unsigned>(0, 4);
    const auto delay = tfmini::retry_delay(policy, attempt);
    RC_ASSERT(delay >= policy.initial);
    RC_ASSERT(delay <= policy.cap);
  });
}
