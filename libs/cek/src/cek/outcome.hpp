#pragma once

// What an evaluation gives: a value, or the reason that it stopped.

#include <cstdint>

namespace cek {

enum class Result : std::uint8_t {
  integer,           // value: the integer
  function,          // the result is a lambda (closure)
  unbound_variable,  // an index is larger than the number of binders
  not_a_function,    // an application of an integer
  not_an_integer,    // add, sub or if_zero with a function
  heap_full,         // the machine has no free heap cell
  out_of_fuel,       // the evaluation did not end in the permitted steps
  bad_term,          // the image is not a term
};

struct Outcome {
  Result result;
  std::uint16_t value;  // 0 unless result is integer

  friend bool operator==(const Outcome&, const Outcome&) = default;
};

}  // namespace cek
