#include <itch/message.hpp>

#include <cstddef>

namespace itch {

namespace {

// Big-endian fields, written one after the other.
class Writer {
 public:
  explicit Writer(char type) { bytes_.push_back(static_cast<std::uint8_t>(type)); }

  Writer& number(std::uint64_t value, std::size_t size) {
    for (std::size_t i = size; i > 0; --i) {
      bytes_.push_back(static_cast<std::uint8_t>(value >> (8 * (i - 1))));
    }
    return *this;
  }

  template <std::size_t N>
  Writer& text(const std::array<char, N>& value) {
    for (char c : value) {
      bytes_.push_back(static_cast<std::uint8_t>(c));
    }
    return *this;
  }

  Writer& header(const Header& value) {
    return number(value.locate, 2).number(value.tracking, 2).number(
        value.timestamp, 6);
  }

  std::vector<std::uint8_t> bytes() const { return bytes_; }

 private:
  std::vector<std::uint8_t> bytes_;
};

// Big-endian fields, read one after the other from a message of the right
// length.
class Reader {
 public:
  explicit Reader(std::span<const std::uint8_t> bytes) : bytes_{bytes} {}

  std::uint64_t number(std::size_t size) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < size; ++i) {
      value = (value << 8) | bytes_[offset_++];
    }
    return value;
  }

  template <std::size_t N>
  std::array<char, N> text() {
    std::array<char, N> value{};
    for (char& c : value) {
      c = static_cast<char>(bytes_[offset_++]);
    }
    return value;
  }

  Header header() {
    Header value{};
    value.locate = static_cast<std::uint16_t>(number(2));
    value.tracking = static_cast<std::uint16_t>(number(2));
    value.timestamp = number(6);
    return value;
  }

 private:
  std::span<const std::uint8_t> bytes_;
  std::size_t offset_ = 1;  // after the type
};

char side_char(Side side) { return side == Side::buy ? 'B' : 'S'; }

std::vector<std::uint8_t> serialize_one(const SystemEvent& event) {
  return Writer{'S'}
      .header(event.header)
      .number(static_cast<std::uint8_t>(event.code), 1)
      .bytes();
}

std::vector<std::uint8_t> serialize_one(const AddOrder& add) {
  Writer writer{add.attribution ? 'F' : 'A'};
  writer.header(add.header)
      .number(add.reference, 8)
      .number(static_cast<std::uint8_t>(side_char(add.side)), 1)
      .number(add.shares, 4)
      .text(add.stock)
      .number(add.price, 4);
  if (add.attribution) {
    writer.text(*add.attribution);
  }
  return writer.bytes();
}

std::vector<std::uint8_t> serialize_one(const OrderExecuted& executed) {
  Writer writer{executed.with_price ? 'C' : 'E'};
  writer.header(executed.header)
      .number(executed.reference, 8)
      .number(executed.shares, 4)
      .number(executed.match, 8);
  if (executed.with_price) {
    writer.number(static_cast<std::uint8_t>(executed.with_price->printable), 1)
        .number(executed.with_price->price, 4);
  }
  return writer.bytes();
}

std::vector<std::uint8_t> serialize_one(const OrderCancel& cancel) {
  return Writer{'X'}
      .header(cancel.header)
      .number(cancel.reference, 8)
      .number(cancel.shares, 4)
      .bytes();
}

std::vector<std::uint8_t> serialize_one(const OrderDelete& erase) {
  return Writer{'D'}.header(erase.header).number(erase.reference, 8).bytes();
}

std::vector<std::uint8_t> serialize_one(const OrderReplace& replace) {
  return Writer{'U'}
      .header(replace.header)
      .number(replace.original, 8)
      .number(replace.reference, 8)
      .number(replace.shares, 4)
      .number(replace.price, 4)
      .bytes();
}

Message parse_system_event(Reader reader) {
  SystemEvent event{};
  event.header = reader.header();
  event.code = static_cast<char>(reader.number(1));
  return event;
}

std::optional<Message> parse_add(Reader reader, bool with_attribution) {
  AddOrder add{};
  add.header = reader.header();
  add.reference = reader.number(8);
  const auto side = static_cast<char>(reader.number(1));
  if (side != 'B' && side != 'S') {
    return std::nullopt;
  }
  add.side = side == 'B' ? Side::buy : Side::sell;
  add.shares = static_cast<std::uint32_t>(reader.number(4));
  add.stock = reader.text<8>();
  add.price = static_cast<std::uint32_t>(reader.number(4));
  if (with_attribution) {
    add.attribution = reader.text<4>();
  }
  return add;
}

Message parse_executed(Reader reader, bool with_price) {
  OrderExecuted executed{};
  executed.header = reader.header();
  executed.reference = reader.number(8);
  executed.shares = static_cast<std::uint32_t>(reader.number(4));
  executed.match = reader.number(8);
  if (with_price) {
    ExecutionPrice price{};
    price.printable = static_cast<char>(reader.number(1));
    price.price = static_cast<std::uint32_t>(reader.number(4));
    executed.with_price = price;
  }
  return executed;
}

Message parse_cancel(Reader reader) {
  OrderCancel cancel{};
  cancel.header = reader.header();
  cancel.reference = reader.number(8);
  cancel.shares = static_cast<std::uint32_t>(reader.number(4));
  return cancel;
}

Message parse_delete(Reader reader) {
  OrderDelete erase{};
  erase.header = reader.header();
  erase.reference = reader.number(8);
  return erase;
}

Message parse_replace(Reader reader) {
  OrderReplace replace{};
  replace.header = reader.header();
  replace.original = reader.number(8);
  replace.reference = reader.number(8);
  replace.shares = static_cast<std::uint32_t>(reader.number(4));
  replace.price = static_cast<std::uint32_t>(reader.number(4));
  return replace;
}

// The length of each type of the subset, or 0 for another type.
std::size_t length_of(char type) {
  switch (type) {
    case 'S':
      return 12;
    case 'A':
      return 36;
    case 'F':
      return 40;
    case 'E':
      return 31;
    case 'C':
      return 36;
    case 'X':
      return 23;
    case 'D':
      return 19;
    case 'U':
      return 35;
    default:
      return 0;
  }
}

}  // namespace

std::vector<std::uint8_t> serialize(const Message& message) {
  return std::visit([](const auto& m) { return serialize_one(m); }, message);
}

std::optional<Message> parse(std::span<const std::uint8_t> bytes) {
  if (bytes.empty()) {
    return std::nullopt;
  }
  const auto type = static_cast<char>(bytes[0]);
  const std::size_t length = length_of(type);
  if (length == 0 || bytes.size() != length) {
    return std::nullopt;
  }
  const Reader reader{bytes};
  switch (type) {
    case 'S':
      return parse_system_event(reader);
    case 'A':
    case 'F':
      return parse_add(reader, type == 'F');
    case 'E':
    case 'C':
      return parse_executed(reader, type == 'C');
    case 'X':
      return parse_cancel(reader);
    case 'D':
      return parse_delete(reader);
    default:  // 'U'
      return parse_replace(reader);
  }
}

}  // namespace itch
