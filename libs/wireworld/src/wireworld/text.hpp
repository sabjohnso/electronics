#pragma once

// The text form of a Wireworld grid: one line for each row, from the top,
// and one character for each cell: '.' empty, 'H' electron head, 't'
// electron tail, '#' conductor.  Each line ends with '\n'.

#include <wireworld/grid.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace wireworld {

std::string print(const Grid& grid);

// The grid of <text>, or nothing if <text> has no rows, rows of different
// lengths, an empty row or another character.  The '\n' after the last row
// is optional.
std::optional<Grid> parse(std::string_view text);

}  // namespace wireworld
