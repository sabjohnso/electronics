#pragma once

// The test oracle: a call-by-value evaluator that substitutes values into
// lambda bodies.  It evaluates from left to right, as the machine does: the
// function before the argument, the left operand before the right one, and
// it checks each operand of add and sub when it has the value.  Each call
// of the evaluator on a sub-term uses one unit of <fuel>.

#include <cek/outcome.hpp>
#include <cek/term.hpp>

#include <cstddef>

namespace cek {

Outcome evaluate(const Term& term, std::size_t fuel);

}  // namespace cek
