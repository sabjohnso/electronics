#pragma once

// A text syntax for terms:
//
//   42             a literal, 0 to 65535
//   #3             the variable with de Bruijn index 3
//   (lam B)        a lambda with the body B
//   (app F A)      the application of F to A
//   (add L R)      L + R
//   (sub L R)      L - R
//   (if0 C Z O)    Z if C is 0, else O
//
// Any white space separates the parts.

#include <cek/term.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace cek {

// The text of <term>, with one space between the parts.
std::string print(const Term& term);

// Nothing when <text> is not exactly one term.
std::optional<Term> parse(std::string_view text);

}  // namespace cek
