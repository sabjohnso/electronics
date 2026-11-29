#include <cek/text.hpp>

#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace cek {

namespace {

struct Keyword {
  std::string_view name;
  Form form;
  std::size_t parts;
};

constexpr std::array<Keyword, 5> keywords{{
    {"lam", Form::lambda, 1},
    {"app", Form::application, 2},
    {"add", Form::add, 2},
    {"sub", Form::sub, 2},
    {"if0", Form::if_zero, 3},
}};

// Reads one term at a time from the text.
class Parser {
 public:
  explicit Parser(std::string_view text) : text_{text} {}

  std::optional<Term> whole() {
    std::optional<Term> term = next();
    skip_space();
    if (position_ != text_.size()) {
      return std::nullopt;
    }
    return term;
  }

 private:
  std::optional<Term> next() {
    skip_space();
    if (accept('(')) {
      return compound();
    }
    if (accept('#')) {
      const auto index = number();
      if (!index) {
        return std::nullopt;
      }
      return variable(*index);
    }
    const auto value = number();
    if (!value) {
      return std::nullopt;
    }
    return literal(*value);
  }

  // The rest of "(keyword part ...)".
  std::optional<Term> compound() {
    const std::string_view name = word();
    for (const Keyword& keyword : keywords) {
      if (keyword.name == name) {
        return parts_of(keyword);
      }
    }
    return std::nullopt;
  }

  std::optional<Term> parts_of(const Keyword& keyword) {
    Term term{keyword.form, 0, {}};
    for (std::size_t part = 0; part < keyword.parts; ++part) {
      std::optional<Term> sub_term = next();
      if (!sub_term) {
        return std::nullopt;
      }
      term.parts.push_back(std::move(*sub_term));
    }
    skip_space();
    if (!accept(')')) {
      return std::nullopt;
    }
    return term;
  }

  // A decimal number from 0 to 65535.
  std::optional<std::uint16_t> number() {
    const std::size_t start = position_;
    std::uint32_t value = 0;
    while (position_ < text_.size() && is_digit(text_[position_])) {
      value = value * 10 + static_cast<std::uint32_t>(text_[position_] - '0');
      if (value > 0xffff) {
        return std::nullopt;
      }
      ++position_;
    }
    if (position_ == start) {
      return std::nullopt;
    }
    return static_cast<std::uint16_t>(value);
  }

  std::string_view word() {
    const std::size_t start = position_;
    while (position_ < text_.size() &&
           std::isalnum(static_cast<unsigned char>(text_[position_]))) {
      ++position_;
    }
    return text_.substr(start, position_ - start);
  }

  bool accept(char c) {
    if (position_ < text_.size() && text_[position_] == c) {
      ++position_;
      return true;
    }
    return false;
  }

  void skip_space() {
    while (position_ < text_.size() &&
           std::isspace(static_cast<unsigned char>(text_[position_]))) {
      ++position_;
    }
  }

  static bool is_digit(char c) { return c >= '0' && c <= '9'; }

  std::string_view text_;
  std::size_t position_ = 0;
};

std::string_view name_of(Form form) {
  for (const Keyword& keyword : keywords) {
    if (keyword.form == form) {
      return keyword.name;
    }
  }
  return {};
}

}  // namespace

std::string print(const Term& term) {
  switch (term.form) {
    case Form::literal:
      return std::to_string(term.number);
    case Form::variable:
      return "#" + std::to_string(term.number);
    default:
      break;
  }
  std::string text = "(" + std::string{name_of(term.form)};
  for (const Term& part : term.parts) {
    text += " " + print(part);
  }
  return text + ")";
}

std::optional<Term> parse(std::string_view text) {
  return Parser{text}.whole();
}

}  // namespace cek
