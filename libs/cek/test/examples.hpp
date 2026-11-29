#pragma once

// Terms with known outcomes, for the reference evaluator and the machine.

#include <cek/outcome.hpp>
#include <cek/term.hpp>

#include <string>
#include <vector>

namespace cek::test {

struct Example {
  std::string name;
  Term term;
  Outcome expected;
};

// Z = \f. (\x. f (\v. x x v)) (\x. f (\v. x x v)), the fixed-point
// combinator for call by value.
inline Term fixed_point() {
  const Term half = lambda(application(
      variable(1),
      lambda(application(application(variable(1), variable(1)),
                         variable(0)))));
  return lambda(application(half, half));
}

// sum = Z (\self. \n. if_zero n 0 (n + self (n - 1)))
inline Term sum_to(std::uint16_t n) {
  const Term step = lambda(lambda(if_zero(
      variable(0), literal(0),
      add(variable(0),
          application(variable(1), sub(variable(0), literal(1)))))));
  return application(application(fixed_point(), step), literal(n));
}

// countdown = Z (\self. \n. if_zero n 0 (self (n - 1))): the recursive
// call is a tail call, so the live cells do not increase.
inline Term countdown(std::uint16_t n) {
  const Term step = lambda(lambda(if_zero(
      variable(0), literal(0),
      application(variable(1), sub(variable(0), literal(1))))));
  return application(application(fixed_point(), step), literal(n));
}

// (\x. x x) (\x. x x) does not end.
inline Term omega() {
  const Term self = lambda(application(variable(0), variable(0)));
  return application(self, self);
}

inline std::vector<Example> examples() {
  const Outcome function{Result::function, 0};
  return {
      {"a literal", literal(5), {Result::integer, 5}},
      {"a lambda", lambda(variable(0)), function},
      {"addition", add(literal(2), literal(3)), {Result::integer, 5}},
      {"subtraction wraps", sub(literal(2), literal(3)),
       {Result::integer, 0xffff}},
      {"identity", application(lambda(variable(0)), literal(7)),
       {Result::integer, 7}},
      {"the outer binder",
       application(application(lambda(lambda(variable(1))), literal(1)),
                   literal(2)),
       {Result::integer, 1}},
      {"if_zero of 0", if_zero(literal(0), literal(1), literal(2)),
       {Result::integer, 1}},
      {"if_zero of 3", if_zero(literal(3), literal(1), literal(2)),
       {Result::integer, 2}},
      {"an unbound index", variable(0), {Result::unbound_variable, 0}},
      {"an unbound index in a body",
       application(lambda(variable(1)), literal(0)),
       {Result::unbound_variable, 0}},
      {"an application of an integer", application(literal(1), literal(2)),
       {Result::not_a_function, 0}},
      {"the argument before the check of the function",
       application(literal(1), variable(0)), {Result::unbound_variable, 0}},
      {"addition of a function", add(lambda(variable(0)), literal(1)),
       {Result::not_an_integer, 0}},
      {"the left operand before the right one",
       add(lambda(variable(0)), variable(0)), {Result::not_an_integer, 0}},
      {"if_zero of a function",
       if_zero(lambda(variable(0)), literal(1), literal(2)),
       {Result::not_an_integer, 0}},
      {"recursion: the sum of 1 to 10", sum_to(10), {Result::integer, 55}},
  };
}

}  // namespace cek::test
