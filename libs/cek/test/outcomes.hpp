#pragma once

// A RapidCheck generator for outcomes: the value is 0 unless the result is
// an integer.

#include <cek/outcome.hpp>

#include <rapidcheck.h>

#include <cstdint>

namespace cek::test {

inline rc::Gen<Outcome> outcome() {
  return rc::gen::map(
      rc::gen::pair(rc::gen::inRange<int>(0, 8),
                    rc::gen::arbitrary<std::uint16_t>()),
      [](const std::pair<int, std::uint16_t>& pair) {
        const auto result = static_cast<Result>(pair.first);
        return Outcome{result,
                       result == Result::integer ? pair.second
                                                 : std::uint16_t{0}};
      });
}

}  // namespace cek::test
