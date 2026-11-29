#include <cek/machine.hpp>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace cek {

namespace {

constexpr unsigned tag_shift = 13;
constexpr std::uint16_t payload_mask = 0x1fff;
constexpr std::uint16_t closure_flag = 0x8000;
constexpr std::uint16_t empty = 0;  // the empty environment or continuation
constexpr std::size_t cell_words = 4;

enum Tag : std::uint16_t {
  variable_tag = 0,
  lambda_tag = 1,
  application_tag = 2,
  literal_tag = 3,
  add_tag = 4,
  sub_tag = 5,
  if_zero_tag = 6,
};

enum Kind : std::uint16_t {
  argument_kind = 1,
  function_kind = 2,
  left_kind = 3,
  right_kind = 4,
  branch_kind = 5,
  forwarded_kind = 6,  // during a collection: the cell has a copy
};

struct Value {
  std::uint16_t first;   // 0, or closure_flag | the lambda node
  std::uint16_t second;  // the integer, or the environment of the closure
};

class Machine {
 public:
  Machine(std::span<const std::uint16_t> image, std::size_t heap_cells)
      : image_{image},
        heap_(heap_cells * cell_words, 0),
        half_cells_{heap_cells > 0 ? (heap_cells - 1) / 2 : 0},
        limit_{1 + half_cells_} {}

  Outcome run(std::size_t fuel) {
    for (std::size_t steps = 0; !stop_; ++steps) {
      if (steps == fuel) {
        return {Result::out_of_fuel, 0};
      }
      if (evaluating_ && next_cell_ == limit_) {
        collect();
      }
      step();
    }
    return *stop_;
  }

 private:
  // One transition: evaluate the control node, or give the value to the
  // continuation.
  void step() {
    if (evaluating_) {
      evaluate();
    } else {
      give_value();
    }
  }

  void evaluate() {
    const std::optional<std::uint16_t> word = fetch(control_);
    if (!word) {
      return;
    }
    const std::uint16_t payload = *word & payload_mask;
    switch (*word >> tag_shift) {
      case variable_tag:
        return look_up(payload);
      case lambda_tag:
        return give({static_cast<std::uint16_t>(closure_flag | control_),
                     environment_});
      case literal_tag:
        if (const auto number = fetch(control_ + 1)) {
          give({0, *number});
        }
        return;
      case application_tag:
        return descend(argument_kind, 1);
      case add_tag:
      case sub_tag:
        return descend(left_kind, 1);
      case if_zero_tag:
        return descend(branch_kind, 2);
      default:
        return finish({Result::bad_term, 0});
    }
  }

  // Pushes a frame that keeps the node and the environment, and evaluates
  // the first part of the node, at <offset>.
  void descend(Kind kind, std::uint16_t offset) {
    if (push(kind, control_, environment_)) {
      control_ = static_cast<std::uint16_t>(control_ + offset);
    }
  }

  void look_up(std::uint16_t index) {
    std::uint16_t cell = environment_;
    for (std::uint16_t link = 0; cell != empty && link < index; ++link) {
      cell = field(cell, 2);
    }
    if (cell == empty) {
      return finish({Result::unbound_variable, 0});
    }
    give({field(cell, 0), field(cell, 1)});
  }

  void give_value() {
    if (continuation_ == empty) {
      return finish(value_.first & closure_flag
                        ? Outcome{Result::function, 0}
                        : Outcome{Result::integer, value_.second});
    }
    const std::uint16_t frame = continuation_;
    const std::uint16_t x = field(frame, 1);
    const std::uint16_t y = field(frame, 2);
    continuation_ = field(frame, 3);
    switch (field(frame, 0)) {
      case argument_kind:
        return after_function(x, y);
      case function_kind:
        return after_argument({x, y});
      case left_kind:
        return after_left(x, y);
      case right_kind:
        return after_right(x, y);
      default:  // branch_kind: only the machine writes frames
        return after_condition(x, y);
    }
  }

  // The function of an application has its value: evaluate the argument.
  void after_function(std::uint16_t node, std::uint16_t environment) {
    if (push(function_kind, value_.first, value_.second)) {
      evaluate_second(node, environment);
    }
  }

  // The argument has its value: enter the body of the function.
  void after_argument(Value function) {
    if (!(function.first & closure_flag)) {
      return finish({Result::not_a_function, 0});
    }
    const std::optional<std::uint16_t> cell = allocate();
    if (!cell) {
      return;
    }
    set_cell(*cell, value_.first, value_.second, function.second, 0);
    environment_ = *cell;
    control_ = static_cast<std::uint16_t>((function.first & ~closure_flag) + 1);
    evaluating_ = true;
  }

  // The left operand has its value: evaluate the right one.
  void after_left(std::uint16_t node, std::uint16_t environment) {
    if (!is_integer()) {
      return finish({Result::not_an_integer, 0});
    }
    if (push(right_kind, node, value_.second)) {
      evaluate_second(node, environment);
    }
  }

  // Both operands have their values.
  void after_right(std::uint16_t node, std::uint16_t left) {
    if (!is_integer()) {
      return finish({Result::not_an_integer, 0});
    }
    const std::optional<std::uint16_t> word = fetch(node);
    if (!word) {
      return;
    }
    const bool is_add = (*word >> tag_shift) == add_tag;
    value_ = {0, static_cast<std::uint16_t>(is_add ? left + value_.second
                                                   : left - value_.second)};
  }

  // The condition of if_zero has its value: evaluate one branch.
  void after_condition(std::uint16_t node, std::uint16_t environment) {
    if (!is_integer()) {
      return finish({Result::not_an_integer, 0});
    }
    if (value_.second == 0) {
      return evaluate_second(node, environment);
    }
    if (const auto other = fetch(node + 1)) {
      control_ = *other;
      environment_ = environment;
      evaluating_ = true;
    }
  }

  // Evaluates the part at the payload address of <node>.
  void evaluate_second(std::uint16_t node, std::uint16_t environment) {
    if (const auto word = fetch(node)) {
      control_ = *word & payload_mask;
      environment_ = environment;
      evaluating_ = true;
    }
  }

  void give(Value value) {
    value_ = value;
    evaluating_ = false;
  }

  bool is_integer() const { return !(value_.first & closure_flag); }

  // Pushes a continuation frame; false when the heap is full.
  bool push(Kind kind, std::uint16_t x, std::uint16_t y) {
    const std::optional<std::uint16_t> cell = allocate();
    if (!cell) {
      return false;
    }
    set_cell(*cell, kind, x, y, continuation_);
    continuation_ = *cell;
    return true;
  }

  std::optional<std::uint16_t> allocate() {
    if (next_cell_ == limit_) {
      finish({Result::heap_full, 0});
      return std::nullopt;
    }
    return static_cast<std::uint16_t>(next_cell_++);
  }

  // Copies the live cells to the other half, and continues there.
  void collect() {
    const std::size_t start = limit_ == 1 + half_cells_ ? 1 + half_cells_ : 1;
    free_cell_ = start;
    continuation_ = forward(continuation_);
    environment_ = forward(environment_);
    for (std::size_t scan = start; scan < free_cell_; ++scan) {
      forward_fields(static_cast<std::uint16_t>(scan));
    }
    clear_half(start == 1 ? 1 + half_cells_ : 1);
    next_cell_ = free_cell_;
    limit_ = start + half_cells_;
  }

  // Writes zeros to the half that starts at <start>.  No live pointer
  // refers to it after a collection, so this has no effect on a correct
  // machine.  A pointer that the collector did not forward then reads
  // zeros, and the tests see the difference; the gateware does not clear.
  void clear_half(std::size_t start) {
    std::fill(heap_.begin() + static_cast<std::ptrdiff_t>(start * cell_words),
              heap_.begin() +
                  static_cast<std::ptrdiff_t>((start + half_cells_) * cell_words),
              std::uint16_t{0});
  }

  // The copy of <cell> in the other half; the first call copies it.
  std::uint16_t forward(std::uint16_t cell) {
    if (cell == empty) {
      return empty;
    }
    if (field(cell, 0) == forwarded_kind) {
      return field(cell, 1);
    }
    const auto copy = static_cast<std::uint16_t>(free_cell_++);
    set_cell(copy, field(cell, 0), field(cell, 1), field(cell, 2),
             field(cell, 3));
    set_field(cell, 0, forwarded_kind);
    set_field(cell, 1, copy);
    return copy;
  }

  // Forwards the pointer fields of the copy <cell>.
  void forward_fields(std::uint16_t cell) {
    const std::uint16_t first = field(cell, 0);
    const bool is_frame = first >= argument_kind && first <= branch_kind;
    if (!is_frame) {  // an environment cell
      if (first & closure_flag) {
        set_field(cell, 1, forward(field(cell, 1)));
      }
      set_field(cell, 2, forward(field(cell, 2)));
      return;
    }
    const bool y_is_pointer =
        first == argument_kind || first == left_kind ||
        first == branch_kind ||
        (first == function_kind && (field(cell, 1) & closure_flag));
    if (y_is_pointer) {
      set_field(cell, 2, forward(field(cell, 2)));
    }
    set_field(cell, 3, forward(field(cell, 3)));
  }

  std::optional<std::uint16_t> fetch(std::size_t address) {
    if (address >= image_.size()) {
      finish({Result::bad_term, 0});
      return std::nullopt;
    }
    return image_[address];
  }

  std::uint16_t field(std::uint16_t cell, std::size_t index) const {
    return heap_[cell * cell_words + index];
  }

  void set_field(std::uint16_t cell, std::size_t index, std::uint16_t word) {
    heap_[cell * cell_words + index] = word;
  }

  void set_cell(std::uint16_t cell, std::uint16_t a, std::uint16_t b,
                std::uint16_t c, std::uint16_t d) {
    const std::size_t base = cell * cell_words;
    heap_[base] = a;
    heap_[base + 1] = b;
    heap_[base + 2] = c;
    heap_[base + 3] = d;
  }

  void finish(Outcome outcome) { stop_ = outcome; }

  std::span<const std::uint16_t> image_;
  std::vector<std::uint16_t> heap_;
  std::size_t half_cells_;
  std::size_t next_cell_ = 1;  // cell 0 is the empty pointer
  std::size_t limit_;          // the end of the current half
  std::size_t free_cell_ = 0;  // during a collection: the next copy

  bool evaluating_ = true;
  std::uint16_t control_ = 0;
  std::uint16_t environment_ = empty;
  std::uint16_t continuation_ = empty;
  Value value_{0, 0};
  std::optional<Outcome> stop_;
};

}  // namespace

Outcome run(std::span<const std::uint16_t> image, Limits limits) {
  return Machine{image, limits.heap_cells}.run(limits.fuel);
}

}  // namespace cek
