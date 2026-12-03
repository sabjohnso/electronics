// book-run [port] [messages] [seed]: sends a random ITCH stream to
// icesugar-book, one message at a time, and checks the bytes of each answer
// with libs/book.  The defaults are /dev/ttyACM0, 2000 messages and the
// seed 1.  The exit status is 0 when each answer is the expected one.
//
// The stream starts with a System Event "start of messages", which makes
// the book of the board a new, empty book.

#include <book/book.hpp>
#include <book/output.hpp>
#include <itch/frame.hpp>
#include <itch/message.hpp>

#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr int answer_timeout_ms = 2000;
constexpr int reset_timeout_ms = 300;
constexpr std::uint32_t middle_price = 1'000'000;  // $100.00
constexpr std::uint32_t cent = 100;
constexpr std::size_t most_live_orders = 2000;

// A random stream of messages for the stock locate 1: adds, executions,
// cancels, deletes and replaces of live orders, around the middle price.
// An execution or a cancel can remove an order that the stream still
// counts as live; a later message about it then gives unknown_order.
class Stream {
 public:
  explicit Stream(unsigned seed) : random_{seed} {}

  itch::Message next() {
    const itch::Header header{1, 0, 0};
    const std::uint32_t choice = pick(100);
    if (live_.empty() || (choice < 45 && live_.size() < most_live_orders)) {
      const std::uint64_t reference = next_reference_++;
      live_.push_back(reference);
      return itch::AddOrder{header, reference, side(), shares(), {}, price(), {}};
    }
    const std::size_t at = pick(static_cast<std::uint32_t>(live_.size()));
    const std::uint64_t reference = live_[at];
    if (choice < 60) {
      return itch::OrderExecuted{header, reference, shares(), 0, {}};
    }
    if (choice < 70) {
      return itch::OrderCancel{header, reference, shares()};
    }
    live_[at] = live_.back();
    live_.pop_back();
    if (choice < 85) {
      return itch::OrderDelete{header, reference};
    }
    const std::uint64_t replacement = next_reference_++;
    live_.push_back(replacement);
    return itch::OrderReplace{header, reference, replacement, shares(), price()};
  }

 private:
  std::uint32_t pick(std::uint32_t limit) {
    return std::uniform_int_distribution<std::uint32_t>{0, limit - 1}(random_);
  }
  itch::Side side() { return pick(2) == 0 ? itch::Side::buy : itch::Side::sell; }
  std::uint32_t shares() { return 1 + pick(500); }
  std::uint32_t price() { return middle_price - 50 * cent + pick(101) * cent; }

  std::mt19937 random_;
  std::vector<std::uint64_t> live_;
  std::uint64_t next_reference_ = 1;
};

// Opens <port> as a raw serial port at 115200 baud, 8N1.
int open_serial(const std::string& port) {
  const int fd = open(port.c_str(), O_RDWR | O_NOCTTY);
  if (fd < 0) {
    return -1;
  }
  termios settings{};
  if (tcgetattr(fd, &settings) != 0) {
    close(fd);
    return -1;
  }
  cfmakeraw(&settings);
  cfsetispeed(&settings, B115200);
  cfsetospeed(&settings, B115200);
  settings.c_cflag |= CLOCAL | CREAD;
  if (tcsetattr(fd, TCSANOW, &settings) != 0) {
    close(fd);
    return -1;
  }
  tcflush(fd, TCIOFLUSH);
  return fd;
}

bool send(int fd, const std::vector<std::uint8_t>& bytes) {
  std::size_t sent = 0;
  while (sent < bytes.size()) {
    const ssize_t count = write(fd, bytes.data() + sent, bytes.size() - sent);
    if (count <= 0) {
      return false;
    }
    sent += static_cast<std::size_t>(count);
  }
  return tcdrain(fd) == 0;
}

// <count> bytes from <fd>, or fewer after the timeout.
std::vector<std::uint8_t> receive(int fd, std::size_t count, int timeout_ms) {
  std::vector<std::uint8_t> bytes;
  pollfd waiting{fd, POLLIN, 0};
  while (bytes.size() < count && poll(&waiting, 1, timeout_ms) > 0) {
    std::uint8_t byte = 0;
    if (read(fd, &byte, 1) != 1) {
      break;
    }
    bytes.push_back(byte);
  }
  return bytes;
}

// Sends the start of messages.  The answer is nothing for an empty book,
// or the empty top: 17 bytes.
bool reset_book(int fd) {
  const itch::SystemEvent start{{0, 0, 0}, 'O'};
  if (!send(fd, itch::frame(start))) {
    return false;
  }
  receive(fd, 17, reset_timeout_ms);
  return true;
}

void print_outputs(const char* label, const std::vector<std::uint8_t>& bytes) {
  book::OutputDecoder decoder;
  std::cerr << label << ":";
  for (const book::Output& output : decoder.feed(bytes)) {
    if (const auto* top = std::get_if<book::TopOfBook>(&output)) {
      std::cerr << " top " << top->bid_size << "@" << top->bid_price << " / "
                << top->ask_size << "@" << top->ask_price;
    } else {
      const auto& error = std::get<book::Error>(output);
      std::cerr << " error " << static_cast<int>(error.code) << " for "
                << error.reference;
    }
  }
  std::cerr << " (" << bytes.size() << " bytes)\n";
}

}  // namespace

int main(int argc, char** argv) {
  const std::string port = argc > 1 ? argv[1] : "/dev/ttyACM0";
  const std::size_t messages = argc > 2 ? std::stoul(argv[2]) : 2000;
  const unsigned seed = argc > 3 ? static_cast<unsigned>(std::stoul(argv[3])) : 1;
  const int fd = open_serial(port);
  if (fd < 0) {
    std::cerr << "book-run: cannot open " << port << "\n";
    return 2;
  }
  if (!reset_book(fd)) {
    std::cerr << "book-run: cannot write to " << port << "\n";
    return 2;
  }
  Stream stream{seed};
  book::Book book{book::Config{}};
  std::size_t outputs = 0;
  const auto begin = std::chrono::steady_clock::now();
  for (std::size_t i = 0; i < messages; ++i) {
    const itch::Message message = stream.next();
    std::vector<std::uint8_t> expected;
    for (const book::Output& output : book.apply(message)) {
      const std::vector<std::uint8_t> bytes = book::encode(output);
      expected.insert(expected.end(), bytes.begin(), bytes.end());
      ++outputs;
    }
    if (!send(fd, itch::frame(message))) {
      std::cerr << "book-run: cannot write to " << port << "\n";
      return 2;
    }
    const std::vector<std::uint8_t> received =
        receive(fd, expected.size(), answer_timeout_ms);
    if (received != expected) {
      std::cerr << "book-run: message " << i << " has another answer\n";
      print_outputs("expected", expected);
      print_outputs("received", received);
      return 1;
    }
  }
  const std::vector<std::uint8_t> extra = receive(fd, 1, 500);
  if (!extra.empty()) {
    std::cerr << "book-run: a byte came after the last answer\n";
    return 1;
  }
  const double seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - begin)
          .count();
  std::cout << messages << " messages, " << outputs
            << " outputs, all as libs/book, in " << seconds << " s\n";
  close(fd);
  return 0;
}
