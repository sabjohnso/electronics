#pragma once

// The CEK machine on words: the specification of gateware/cek.
//
// The heap is <heap_cells> cells of 4 words of 16 bits.  Cell 0 is the
// empty pointer; the machine takes cells 1, 2, 3, ... in turn and never
// frees one.  A value is two words: (0, n) for the integer n, or
// (0x8000 | the address of a lambda node, environment) for a closure.
//
//   environment cell   [value word 1, value word 2, next, 0]
//   continuation cell  [kind, x, y, next]
//     1 argument: x = application node, y = environment
//     2 function: x, y = the function value
//     3 left:     x = add or sub node, y = environment
//     4 right:    x = add or sub node, y = the left integer
//     5 branch:   x = if_zero node, y = environment
//
// Each transition uses one unit of <fuel>, also the last one, which gives
// the value of the program to the empty continuation.

#include <cek/outcome.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace cek {

struct Limits {
  std::size_t heap_cells;
  std::size_t fuel;
};

Outcome run(std::span<const std::uint16_t> image, Limits limits);

}  // namespace cek
