#include <cek/wire.hpp>

#include <array>
#include <cstddef>

namespace cek {

namespace {

struct Reason {
  Result result;
  std::string_view text;
};

constexpr std::array<Reason, 6> reasons{{
    {Result::unbound_variable, "unbound variable"},
    {Result::not_a_function, "not a function"},
    {Result::not_an_integer, "not an integer"},
    {Result::heap_full, "heap full"},
    {Result::out_of_fuel, "out of fuel"},
    {Result::bad_term, "bad term"},
}};

constexpr std::string_view end_of_line = "\r\n";
constexpr std::string_view error_prefix = "error: ";
constexpr std::string_view function_text = "function";

void append_word(std::vector<std::uint8_t>& bytes, std::size_t word) {
  bytes.push_back(static_cast<std::uint8_t>((word >> 8) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>(word & 0xff));
}

std::string_view body_of(Outcome outcome) {
  for (const Reason& reason : reasons) {
    if (reason.result == outcome.result) {
      return reason.text;
    }
  }
  return {};
}

// A decimal number from 0 to 65535 with no sign and no leading space.
std::optional<std::uint16_t> decimal(std::string_view text) {
  if (text.empty()) {
    return std::nullopt;
  }
  std::uint32_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') {
      return std::nullopt;
    }
    value = value * 10 + static_cast<std::uint32_t>(c - '0');
    if (value > 0xffff) {
      return std::nullopt;
    }
  }
  return static_cast<std::uint16_t>(value);
}

}  // namespace

std::vector<std::uint8_t> frame(std::span<const std::uint16_t> image) {
  std::vector<std::uint8_t> bytes{load_command};
  append_word(bytes, image.size());
  for (std::uint16_t word : image) {
    append_word(bytes, word);
  }
  return bytes;
}

std::string reply_text(Outcome outcome) {
  switch (outcome.result) {
    case Result::integer:
      return std::to_string(outcome.value) + std::string{end_of_line};
    case Result::function:
      return std::string{function_text} + std::string{end_of_line};
    default:
      return std::string{error_prefix} + std::string{body_of(outcome)} +
             std::string{end_of_line};
  }
}

std::optional<Outcome> parse_reply(std::string_view line) {
  if (line.ends_with(end_of_line)) {
    line.remove_suffix(end_of_line.size());
  }
  if (line == function_text) {
    return Outcome{Result::function, 0};
  }
  if (line.starts_with(error_prefix)) {
    line.remove_prefix(error_prefix.size());
    for (const Reason& reason : reasons) {
      if (reason.text == line) {
        return Outcome{reason.result, 0};
      }
    }
    return std::nullopt;
  }
  if (const auto value = decimal(line)) {
    return Outcome{Result::integer, *value};
  }
  return std::nullopt;
}

}  // namespace cek
