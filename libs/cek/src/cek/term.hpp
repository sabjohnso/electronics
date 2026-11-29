#pragma once

// The terms of the CEK machine: the untyped lambda calculus with de Bruijn
// indices, 16-bit integers, addition, subtraction and a test for zero.
// Integer arithmetic wraps modulo 2^16.

#include <cstdint>
#include <vector>

namespace cek {

enum class Form : std::uint8_t {
  variable,     // number: the de Bruijn index
  lambda,       // parts: the body
  application,  // parts: the function, the argument
  literal,      // number: the value
  add,          // parts: the left operand, the right operand
  sub,          // parts: the left operand, the right operand
  if_zero,      // parts: the condition, the "zero" branch, the other branch
};

struct Term {
  Form form;
  std::uint16_t number;
  std::vector<Term> parts;

  friend bool operator==(const Term&, const Term&) = default;
};

Term variable(std::uint16_t index);
Term lambda(Term body);
Term application(Term function, Term argument);
Term literal(std::uint16_t value);
Term add(Term left, Term right);
Term sub(Term left, Term right);
Term if_zero(Term condition, Term zero, Term other);

}  // namespace cek
