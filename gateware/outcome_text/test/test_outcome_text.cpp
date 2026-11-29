#include "Voutcome_text.h"
#include "outcomes.hpp"

#include <cek/wire.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstddef>
#include <string>
#include <vector>

namespace {

// The levels of <ready> in turn, again from the start after the last one.
using ReadyPattern = std::vector<bool>;

std::vector<std::string> lines_for(const std::vector<cek::Outcome>& outcomes,
                                   const ReadyPattern& ready);

std::vector<std::string> replies_of(const std::vector<cek::Outcome>& outcomes) {
  std::vector<std::string> replies;
  for (const cek::Outcome& outcome : outcomes) {
    replies.push_back(cek::reply_text(outcome));
  }
  return replies;
}

}  // namespace

TEST_CASE("the line of each outcome is its reply text") {
  rc::prop("lines(outcomes) == reply_text(outcomes)",
           [](ReadyPattern ready) {
             ready.push_back(true);
             const auto outcomes = *rc::gen::container<
                 std::vector<cek::Outcome>>(cek::test::outcome());
             RC_ASSERT(lines_for(outcomes, ready) == replies_of(outcomes));
           });
}

TEST_CASE("the line of 0 is one digit") {
  REQUIRE(lines_for({{cek::Result::integer, 0}}, {true}) ==
          std::vector<std::string>{"0\r\n"});
}

namespace {

// The clock of an outcome_text, with a reader that takes each byte when
// <ready> is high.
class Reader {
 public:
  explicit Reader(const ReadyPattern& ready) : text_{&context_}, ready_{ready} {
    text_.clk = 0;
    text_.show = 0;
    text_.eval();
  }

  // Shows <outcome>, then runs the clock until its line is complete or the
  // time for a line is over.
  void show(const cek::Outcome& outcome) {
    text_.show = 1;
    text_.result = static_cast<std::uint8_t>(outcome.result);
    text_.value = outcome.value;
    tick();
    text_.show = 0;
    const std::size_t lines = lines_.size();
    const std::size_t limit = cycle_ + 40 * ready_.size();
    while (lines_.size() == lines && cycle_ < limit) {
      tick();
    }
  }

  std::vector<std::string> lines() const { return lines_; }

 private:
  void tick() {
    text_.ready = ready_[cycle_ % ready_.size()];
    text_.eval();
    const bool taken = text_.valid && text_.ready;
    const char byte = static_cast<char>(text_.data);
    text_.clk = 1;
    text_.eval();
    text_.clk = 0;
    text_.eval();
    ++cycle_;
    if (taken) {
      line_ += byte;
      if (byte == '\n') {
        lines_.push_back(line_);
        line_.clear();
      }
    }
  }

  VerilatedContext context_;
  Voutcome_text text_;
  ReadyPattern ready_;
  std::size_t cycle_ = 0;
  std::string line_;
  std::vector<std::string> lines_;
};

std::vector<std::string> lines_for(const std::vector<cek::Outcome>& outcomes,
                                   const ReadyPattern& ready) {
  Reader reader{ready};
  for (const cek::Outcome& outcome : outcomes) {
    reader.show(outcome);
  }
  return reader.lines();
}

}  // namespace
