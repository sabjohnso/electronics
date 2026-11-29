#include <wireworld/text.hpp>

#include <cstddef>
#include <vector>

namespace wireworld {

namespace {

constexpr char empty_char = '.';
constexpr char head_char = 'H';
constexpr char tail_char = 't';
constexpr char conductor_char = '#';

char char_of(Cell cell) {
  switch (cell) {
    case Cell::head:
      return head_char;
    case Cell::tail:
      return tail_char;
    case Cell::conductor:
      return conductor_char;
    case Cell::empty:
      break;
  }
  return empty_char;
}

std::optional<Cell> cell_of(char c) {
  switch (c) {
    case empty_char:
      return Cell::empty;
    case head_char:
      return Cell::head;
    case tail_char:
      return Cell::tail;
    case conductor_char:
      return Cell::conductor;
    default:
      return std::nullopt;
  }
}

// The lines of <text>, without their '\n'.
std::vector<std::string_view> lines_of(std::string_view text) {
  std::vector<std::string_view> lines;
  while (!text.empty()) {
    const std::size_t end = text.find('\n');
    lines.push_back(text.substr(0, end));
    text = end == std::string_view::npos ? std::string_view{}
                                         : text.substr(end + 1);
  }
  return lines;
}

bool is_rectangle(const std::vector<std::string_view>& lines) {
  for (std::string_view line : lines) {
    if (line.empty() || line.size() != lines.front().size()) {
      return false;
    }
  }
  return !lines.empty();
}

}  // namespace

std::string print(const Grid& grid) {
  std::string text;
  for (std::size_t y = 0; y < grid.height(); ++y) {
    for (std::size_t x = 0; x < grid.width(); ++x) {
      text += char_of(grid.at(x, y));
    }
    text += '\n';
  }
  return text;
}

std::optional<Grid> parse(std::string_view text) {
  const std::vector<std::string_view> lines = lines_of(text);
  if (!is_rectangle(lines)) {
    return std::nullopt;
  }
  Grid grid{lines.front().size(), lines.size()};
  for (std::size_t y = 0; y < lines.size(); ++y) {
    for (std::size_t x = 0; x < lines[y].size(); ++x) {
      const std::optional<Cell> cell = cell_of(lines[y][x]);
      if (!cell) {
        return std::nullopt;
      }
      grid.set(x, y, *cell);
    }
  }
  return grid;
}

}  // namespace wireworld
