#pragma once

// The CEK machine on words: the specification of gateware/cek.
//
// The heap is <heap_cells> cells of 4 words of 16 bits.  Cell 0 is the
// empty pointer.  The other cells make two halves of (heap_cells - 1) / 2
// cells: cells 1 to half, and cells half + 1 to 2 * half.  The machine
// takes the cells of the current half in turn.  A value is two words:
// (0, n) for the integer n, or (0x8000 | the address of a lambda node,
// environment) for a closure.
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
//
// Garbage collection (Cheney): when the current half is full at the start
// of a transition that evaluates a node, the machine copies each live cell
// to the other half and continues there.  The roots are the continuation,
// then the environment.  (Each transition that allocates a cell ends with
// the evaluation of a node, so the machine gives a value with a full heap
// only after a collection that freed no cell.)  The copy of a cell takes the
// next free cell of the other half; the old cell then holds [6, the new
// address].  The scan goes through the copies in order, and forwards the
// pointer fields of each one in the order of its words: word 1 of an
// environment cell with a closure value, word 2 of an environment cell;
// word 2 of an argument, left or branch frame, or of a function frame with
// a closure; word 3 of each frame.  A collection is not a transition and
// uses no fuel.  When the collection frees no cell, the next allocation
// stops the machine with heap_full.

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
