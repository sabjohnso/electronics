#include <cek/image.hpp>

#include <cstddef>
#include <utility>

namespace cek {

namespace {

constexpr unsigned tag_shift = 13;
constexpr std::uint16_t payload_mask = 0x1fff;

std::uint16_t tag_of(Form form) { return static_cast<std::uint16_t>(form); }

std::uint16_t node_word(Form form, std::size_t payload) {
  return static_cast<std::uint16_t>((tag_of(form) << tag_shift) | payload);
}

// Appends <term> in pre-order; false when it does not fit.
class Encoder {
 public:
  bool put(const Term& term) {
    const std::size_t node = image_.size();
    switch (term.form) {
      case Form::variable:
        return term.number <= payload_mask &&
               append(node_word(Form::variable, term.number));
      case Form::lambda:
        return append(node_word(Form::lambda, 0)) && put(term.parts[0]);
      case Form::literal:
        return append(node_word(Form::literal, 0)) && append(term.number);
      case Form::application:
      case Form::add:
      case Form::sub:
        return append(0) && put(term.parts[0]) &&
               patch(node, node_word(term.form, image_.size())) &&
               put(term.parts[1]);
      case Form::if_zero:
        return append(0) && append(0) && put(term.parts[0]) &&
               patch(node, node_word(Form::if_zero, image_.size())) &&
               put(term.parts[1]) &&
               patch(node + 1, static_cast<std::uint16_t>(image_.size())) &&
               put(term.parts[2]);
    }
    return false;
  }

  Image take() { return std::move(image_); }

 private:
  bool append(std::uint16_t word) {
    if (image_.size() == max_image_words) {
      return false;
    }
    image_.push_back(word);
    return true;
  }

  // The address of the next node must fit in a payload.
  bool patch(std::size_t at, std::uint16_t word) {
    if (image_.size() > payload_mask) {
      return false;
    }
    image_[at] = word;
    return true;
  }

  Image image_;
};

// Reads the node at an address; each child address must be larger than
// the address of its node, so that decoding ends.
class Decoder {
 public:
  explicit Decoder(std::span<const std::uint16_t> words) : words_{words} {}

  std::optional<Term> node(std::size_t address) const {
    if (address >= words_.size()) {
      return std::nullopt;
    }
    const std::uint16_t word = words_[address];
    const std::size_t payload = word & payload_mask;
    switch (word >> tag_shift) {
      case 0:
        return variable(static_cast<std::uint16_t>(payload));
      case 1:
        return unary(address);
      case 2:
        return binary(application, address, payload);
      case 3:
        if (address + 1 >= words_.size()) {
          return std::nullopt;
        }
        return literal(words_[address + 1]);
      case 4:
        return binary(add, address, payload);
      case 5:
        return binary(sub, address, payload);
      case 6:
        return branch(address, payload);
      default:
        return std::nullopt;
    }
  }

 private:
  std::optional<Term> unary(std::size_t address) const {
    auto body = node(address + 1);
    if (!body) {
      return std::nullopt;
    }
    return lambda(std::move(*body));
  }

  std::optional<Term> binary(Term (*make)(Term, Term), std::size_t address,
                             std::size_t second) const {
    if (second <= address) {
      return std::nullopt;
    }
    auto first_part = node(address + 1);
    auto second_part = node(second);
    if (!first_part || !second_part) {
      return std::nullopt;
    }
    return make(std::move(*first_part), std::move(*second_part));
  }

  std::optional<Term> branch(std::size_t address, std::size_t zero) const {
    if (address + 1 >= words_.size()) {
      return std::nullopt;
    }
    const std::size_t other = words_[address + 1];
    if (zero <= address || other <= address) {
      return std::nullopt;
    }
    auto condition = node(address + 2);
    auto zero_part = node(zero);
    auto other_part = node(other);
    if (!condition || !zero_part || !other_part) {
      return std::nullopt;
    }
    return if_zero(std::move(*condition), std::move(*zero_part),
                   std::move(*other_part));
  }

  std::span<const std::uint16_t> words_;
};

}  // namespace

std::optional<Image> encode(const Term& term) {
  Encoder encoder;
  if (!encoder.put(term)) {
    return std::nullopt;
  }
  return encoder.take();
}

std::optional<Term> decode(std::span<const std::uint16_t> words) {
  return Decoder{words}.node(0);
}

}  // namespace cek
