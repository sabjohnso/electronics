#include "Vstream_switch.h"

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include <cstdint>

namespace {

// The signals of one byte source.
struct Source {
  bool valid;
  bool dc;
  std::uint8_t data;

  bool operator==(const Source&) const = default;
};

// What the sink sees, and the ready signal that each source gets.
struct Outputs {
  Source sink;
  bool first_ready;
  bool second_ready;
};

Outputs switch_outputs(bool select, const Source& first, const Source& second,
                       bool ready) {
  VerilatedContext context;
  Vstream_switch stream{&context};
  stream.select = select;
  stream.first_valid = first.valid;
  stream.first_dc = first.dc;
  stream.first_data = first.data;
  stream.second_valid = second.valid;
  stream.second_dc = second.dc;
  stream.second_data = second.data;
  stream.ready = ready;
  stream.eval();
  return {{stream.valid != 0, stream.dc != 0, stream.data},
          stream.first_ready != 0,
          stream.second_ready != 0};
}

}  // namespace

namespace rc {

template <>
struct Arbitrary<Source> {
  static Gen<Source> arbitrary() {
    return gen::build<Source>(gen::set(&Source::valid), gen::set(&Source::dc),
                              gen::set(&Source::data));
  }
};

}  // namespace rc

TEST_CASE("the sink sees the selected source, and only it gets ready") {
  rc::prop("switch(select, a, b, ready) routes the selected source",
           [](bool select, const Source& first, const Source& second,
              bool ready) {
             const Outputs out = switch_outputs(select, first, second, ready);
             RC_ASSERT(out.sink == (select ? second : first));
             RC_ASSERT(out.first_ready == (ready && !select));
             RC_ASSERT(out.second_ready == (ready && select));
           });
}
