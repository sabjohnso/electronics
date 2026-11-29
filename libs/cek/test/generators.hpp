#pragma once

// RapidCheck generators for cek terms.

#include <cek/term.hpp>
#include <cek/text.hpp>

#include <rapidcheck.h>

#include <cstdint>
#include <ostream>

namespace cek {

// RapidCheck shows a counterexample term in the text syntax.
inline void showValue(const Term& term, std::ostream& out) {
  out << print(term);
}

}  // namespace cek

namespace cek::test {

// A term in which each index is at most <binders>: an index equal to
// <binders> is unbound, so some terms stop with unbound_variable.  <size>
// limits the depth.
inline rc::Gen<Term> term_with(int binders, int size) {
  const auto unbound = static_cast<std::uint16_t>(binders);
  const auto number = rc::gen::oneOf(rc::gen::inRange<std::uint16_t>(0, 4),
                                     rc::gen::arbitrary<std::uint16_t>());
  const auto unbound_leaf = rc::gen::just(variable(unbound));
  const auto literal_leaf = rc::gen::map(number, literal);
  const auto leaf =
      binders == 0
          ? rc::gen::weightedOneOf<Term>({{6, literal_leaf}, {1, unbound_leaf}})
          : rc::gen::weightedOneOf<Term>(
                {{6, literal_leaf},
                 {1, unbound_leaf},
                 {6, rc::gen::map(rc::gen::inRange<std::uint16_t>(0, unbound),
                                  variable)}});
  if (size <= 0) {
    return leaf;
  }
  const auto inner = [binders, size] {
    return rc::gen::lazy([binders, size] {
      return term_with(binders, size / 2);
    });
  };
  const auto body = rc::gen::lazy([binders, size] {
    return term_with(binders + 1, size - 1);
  });
  return rc::gen::oneOf(
      leaf, rc::gen::map(body, lambda),
      rc::gen::apply(application, inner(), inner()),
      rc::gen::apply(add, inner(), inner()),
      rc::gen::apply(sub, inner(), inner()),
      rc::gen::apply(if_zero, inner(), inner(), inner()),
      // An application of a lambda, to use the argument often.
      rc::gen::apply(
          [](Term function_body, Term argument) {
            return application(lambda(std::move(function_body)),
                               std::move(argument));
          },
          rc::gen::lazy([binders, size] {
            return term_with(binders + 1, size / 2);
          }),
          inner()));
}

inline rc::Gen<Term> term() {
  return rc::gen::withSize(
      [](int size) { return term_with(0, size / 8); });
}

}  // namespace cek::test
