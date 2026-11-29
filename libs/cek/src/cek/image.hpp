#pragma once

// The word format of a term: the program image that the machine reads.
// The nodes are in pre-order, and the root is at address 0.  Bits 15-13 of
// the first word of a node hold its form, bits 12-0 a payload:
//
//   variable     [0 | index]
//   lambda       [1]                      the body follows
//   application  [2 | argument address]   the function follows
//   literal      [3], [value]
//   add          [4 | right address]      the left operand follows
//   sub          [5 | right address]      the left operand follows
//   if_zero      [6 | zero address], [other address]
//                                         the condition follows
//
// A payload has 13 bits, so an image has at most 8192 words and an index is
// at most 8191.

#include <cek/term.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace cek {

using Image = std::vector<std::uint16_t>;

inline constexpr std::size_t max_image_words = 8192;

// Nothing when the image is too large or an index does not fit.
std::optional<Image> encode(const Term& term);

// Nothing when the words are not a term in the format above.
std::optional<Term> decode(std::span<const std::uint16_t> words);

}  // namespace cek
