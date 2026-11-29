#include "examples.hpp"
#include "generators.hpp"

#include <cek/text.hpp>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

TEST_CASE("the text of a term has one space between the parts") {
  REQUIRE(cek::print(cek::application(cek::lambda(cek::variable(0)),
                                      cek::literal(7))) ==
          "(app (lam #0) 7)");
  REQUIRE(cek::print(cek::if_zero(cek::literal(0),
                                  cek::add(cek::literal(1), cek::literal(2)),
                                  cek::sub(cek::literal(3), cek::variable(1)))) ==
          "(if0 0 (add 1 2) (sub 3 #1))");
}

TEST_CASE("parse is the inverse of print") {
  rc::prop("parse(print(term)) == term", [] {
    const cek::Term term = *cek::test::term();
    RC_ASSERT(cek::parse(cek::print(term)) == term);
  });
}

TEST_CASE("parse accepts any white space between the parts") {
  REQUIRE(cek::parse("  (app\n\t(lam   #0 )\r\n 7 ) ") ==
          cek::application(cek::lambda(cek::variable(0)), cek::literal(7)));
  REQUIRE(cek::parse(cek::print(cek::test::sum_to(10))) ==
          cek::test::sum_to(10));
}

TEST_CASE("parse refuses text that is not exactly one term") {
  for (const char* text :
       {"", "(", ")", "(app 1)", "(app 1 2 3)", "(lam)", "(mul 1 2)",
        "65536", "#65536", "#", "-1", "1 2", "(add 1 2))", "x", "(if0 1 2)"}) {
    INFO(text);
    CHECK_FALSE(cek::parse(text).has_value());
  }
}
