#include "Vcolour_command.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>
#include <map>
#include <string>

namespace {

// A colour: the brightness of red, green and blue.
struct Colour {
  std::uint8_t red;
  std::uint8_t green;
  std::uint8_t blue;

  bool operator==(const Colour&) const = default;
};

// The letter commands and their colours.
const std::map<char, Colour> presets{
    {'k', {0x00, 0x00, 0x00}}, {'r', {0xff, 0x00, 0x00}},
    {'g', {0x00, 0xff, 0x00}}, {'b', {0x00, 0x00, 0xff}},
    {'y', {0xff, 0xff, 0x00}}, {'c', {0x00, 0xff, 0xff}},
    {'m', {0xff, 0x00, 0xff}}, {'w', {0xff, 0xff, 0xff}},
};

Colour colour_after(const std::string& text);
std::string hex_command(const Colour& colour, bool upper_case);
bool is_command(char character);

}  // namespace

namespace rc {

template <>
struct Arbitrary<Colour> {
  static Gen<Colour> arbitrary() {
    return gen::build<Colour>(gen::set(&Colour::red), gen::set(&Colour::green),
                              gen::set(&Colour::blue));
  }
};

}  // namespace rc

TEST_CASE("the colour starts as off") {
  REQUIRE(colour_after("") == Colour{0, 0, 0});
}

TEST_CASE("# and six hex digits set that colour, whatever came before") {
  rc::prop("colour(noise + format(c)) == c",
           [](const std::string& noise, const Colour& colour, bool upper) {
             RC_ASSERT(colour_after(noise + hex_command(colour, upper)) ==
                       colour);
           });
}

// The line feed cancels an unfinished #rrggbb in the noise.  Without it,
// "#" + "b" would be the start of a hex command, not the letter b.
TEST_CASE("a letter command sets its preset colour") {
  rc::prop("colour(noise + line feed + letter) == preset(letter)",
           [](const std::string& noise) {
             const auto letter = *rc::gen::elementOf(std::string{"krgbycmw"});
             RC_ASSERT(colour_after(noise + '\n' + letter) ==
                       presets.at(letter));
           });
}

TEST_CASE("inside a hex command, b and c are digits, not letters") {
  REQUIRE(colour_after("#b") == Colour{0, 0, 0});
  REQUIRE(colour_after("#bbccdd") == Colour{0xbb, 0xcc, 0xdd});
}

TEST_CASE("other characters do not change the colour") {
  rc::prop("colour(letter + others) == preset(letter)",
           [](const std::string& others) {
             const auto letter = *rc::gen::elementOf(std::string{"krgbycmw"});
             std::string text{letter};
             for (const char character : others) {
               if (!is_command(character)) {
                 text += character;
               }
             }
             RC_ASSERT(colour_after(text) == presets.at(letter));
           });
}

TEST_CASE("a letter cancels an unfinished hex command") {
  REQUIRE(colour_after("#12r") == presets.at('r'));
  REQUIRE(colour_after("#12345") == Colour{0, 0, 0});
}

namespace {

bool is_command(char character) {
  return character == '#' || presets.contains(character);
}

std::string hex_command(const Colour& colour, bool upper_case) {
  const char* digits = upper_case ? "0123456789ABCDEF" : "0123456789abcdef";
  std::string text{"#"};
  for (const std::uint8_t channel : {colour.red, colour.green, colour.blue}) {
    text += digits[channel >> 4];
    text += digits[channel & 0x0f];
  }
  return text;
}

// Gives each character of <text> to a new colour_command, one each clock
// cycle, and returns its colour.
Colour colour_after(const std::string& text) {
  VerilatedContext context;
  Vcolour_command command{&context};
  command.clk = 0;
  command.valid = 0;
  command.eval();
  for (const char character : text) {
    command.data = static_cast<std::uint8_t>(character);
    command.valid = 1;
    command.clk = 1;
    command.eval();
    command.clk = 0;
    command.eval();
  }
  return {command.red, command.green, command.blue};
}

}  // namespace
