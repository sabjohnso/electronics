#include <cek/term.hpp>

#include <utility>

namespace cek {

Term variable(std::uint16_t index) { return {Form::variable, index, {}}; }

Term lambda(Term body) { return {Form::lambda, 0, {std::move(body)}}; }

Term application(Term function, Term argument) {
  return {Form::application, 0, {std::move(function), std::move(argument)}};
}

Term literal(std::uint16_t value) { return {Form::literal, value, {}}; }

Term add(Term left, Term right) {
  return {Form::add, 0, {std::move(left), std::move(right)}};
}

Term sub(Term left, Term right) {
  return {Form::sub, 0, {std::move(left), std::move(right)}};
}

Term if_zero(Term condition, Term zero, Term other) {
  return {Form::if_zero, 0,
          {std::move(condition), std::move(zero), std::move(other)}};
}

}  // namespace cek
