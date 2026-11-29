#include <cek/reference.hpp>

#include <cstdint>
#include <utility>
#include <variant>

namespace cek {

namespace {

// A value is a literal or a lambda; an error is the outcome that stops the
// evaluation.
using Evaluation = std::variant<Term, Outcome>;

Outcome outcome_of(const Term& value);
Term substitute(const Term& body, const Term& value);

class Evaluator {
 public:
  explicit Evaluator(std::size_t fuel) : fuel_{fuel} {}

  Evaluation eval(const Term& term) {
    if (fuel_ == 0) {
      return Outcome{Result::out_of_fuel, 0};
    }
    --fuel_;
    switch (term.form) {
      case Form::literal:
      case Form::lambda:
        return term;
      case Form::variable:
        // Substitution replaces each bound index, so this one is unbound.
        return Outcome{Result::unbound_variable, 0};
      case Form::application:
        return apply(term);
      case Form::add:
      case Form::sub:
        return arithmetic(term);
      case Form::if_zero:
        return branch(term);
    }
    return Outcome{Result::bad_term, 0};
  }

 private:
  Evaluation apply(const Term& term) {
    Evaluation function = eval(term.parts[0]);
    if (std::holds_alternative<Outcome>(function)) {
      return function;
    }
    Evaluation argument = eval(term.parts[1]);
    if (std::holds_alternative<Outcome>(argument)) {
      return argument;
    }
    const Term& f = std::get<Term>(function);
    if (f.form != Form::lambda) {
      return Outcome{Result::not_a_function, 0};
    }
    return eval(substitute(f.parts[0], std::get<Term>(argument)));
  }

  Evaluation arithmetic(const Term& term) {
    Evaluation left = integer(term.parts[0]);
    if (std::holds_alternative<Outcome>(left)) {
      return left;
    }
    Evaluation right = integer(term.parts[1]);
    if (std::holds_alternative<Outcome>(right)) {
      return right;
    }
    const std::uint16_t a = std::get<Term>(left).number;
    const std::uint16_t b = std::get<Term>(right).number;
    return literal(static_cast<std::uint16_t>(
        term.form == Form::add ? a + b : a - b));
  }

  Evaluation branch(const Term& term) {
    Evaluation condition = integer(term.parts[0]);
    if (std::holds_alternative<Outcome>(condition)) {
      return condition;
    }
    return eval(std::get<Term>(condition).number == 0 ? term.parts[1]
                                                      : term.parts[2]);
  }

  // The value of <term>, which must be a literal.
  Evaluation integer(const Term& term) {
    Evaluation value = eval(term);
    if (std::holds_alternative<Term>(value) &&
        std::get<Term>(value).form != Form::literal) {
      return Outcome{Result::not_an_integer, 0};
    }
    return value;
  }

  std::size_t fuel_;
};

Outcome outcome_of(const Term& value) {
  if (value.form == Form::literal) {
    return {Result::integer, value.number};
  }
  return {Result::function, 0};
}

// Adds <by> to each index of <term> that is at least <cutoff>.
Term shift(const Term& term, int by, std::uint16_t cutoff) {
  if (term.form == Form::variable) {
    return term.number < cutoff
               ? term
               : variable(static_cast<std::uint16_t>(term.number + by));
  }
  Term result{term.form, term.number, {}};
  const std::uint16_t inner =
      term.form == Form::lambda ? static_cast<std::uint16_t>(cutoff + 1)
                                : cutoff;
  for (const Term& part : term.parts) {
    result.parts.push_back(shift(part, by, inner));
  }
  return result;
}

// Replaces index <index> in <term> with <value>, which is shifted under
// each binder.
Term replace(const Term& term, std::uint16_t index, const Term& value) {
  if (term.form == Form::variable) {
    return term.number == index ? value : term;
  }
  Term result{term.form, term.number, {}};
  for (const Term& part : term.parts) {
    result.parts.push_back(
        term.form == Form::lambda
            ? replace(part, static_cast<std::uint16_t>(index + 1),
                      shift(value, 1, 0))
            : replace(part, index, value));
  }
  return result;
}

// The body of a lambda with its index 0 replaced by <value>: the beta rule.
Term substitute(const Term& body, const Term& value) {
  return shift(replace(body, 0, shift(value, 1, 0)), -1, 0);
}

}  // namespace

Outcome evaluate(const Term& term, std::size_t fuel) {
  Evaluation result = Evaluator{fuel}.eval(term);
  if (std::holds_alternative<Outcome>(result)) {
    return std::get<Outcome>(result);
  }
  return outcome_of(std::get<Term>(result));
}

}  // namespace cek
