// cek-run: sends a term to the icesugar-cek design and prints its reply.
//
//   cek-run [--port /dev/ttyACM0] [term]
//
// The term is in the text syntax of libs/cek/src/cek/text.hpp.  Without a
// term argument, cek-run reads the term from standard input.

#include <cek/image.hpp>
#include <cek/text.hpp>
#include <cek/wire.hpp>

#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr int reply_timeout_ms = 30'000;

struct Arguments {
  std::string port = "/dev/ttyACM0";
  std::optional<std::string> term;
};

std::optional<Arguments> parse_arguments(int argc, char** argv);
std::optional<std::vector<std::uint8_t>> frame_of(const std::string& text);
int open_serial(const std::string& port);
bool send(int fd, const std::vector<std::uint8_t>& bytes);
std::optional<std::string> receive_line(int fd);

}  // namespace

int main(int argc, char** argv) {
  const auto arguments = parse_arguments(argc, argv);
  if (!arguments) {
    std::cerr << "usage: cek-run [--port /dev/ttyACM0] [term]\n";
    return 2;
  }
  const std::string text =
      arguments->term ? *arguments->term
                      : std::string{std::istreambuf_iterator<char>{std::cin},
                                    std::istreambuf_iterator<char>{}};
  const auto bytes = frame_of(text);
  if (!bytes) {
    return 2;
  }
  const int fd = open_serial(arguments->port);
  if (fd < 0) {
    std::perror(arguments->port.c_str());
    return 1;
  }
  if (!send(fd, *bytes)) {
    std::perror("write");
    return 1;
  }
  const auto line = receive_line(fd);
  close(fd);
  if (!line) {
    std::cerr << "no reply from the board\n";
    return 1;
  }
  std::cout << *line << '\n';
  return cek::parse_reply(*line) ? 0 : 1;
}

namespace {

std::optional<Arguments> parse_arguments(int argc, char** argv) {
  Arguments arguments;
  for (int i = 1; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--port" && i + 1 < argc) {
      arguments.port = argv[++i];
    } else if (!arguments.term) {
      arguments.term = argument;
    } else {
      return std::nullopt;
    }
  }
  return arguments;
}

// The frame of the term in <text>, or nothing after a message.
std::optional<std::vector<std::uint8_t>> frame_of(const std::string& text) {
  const auto term = cek::parse(text);
  if (!term) {
    std::cerr << "not a term: " << text << '\n';
    return std::nullopt;
  }
  const auto image = cek::encode(*term);
  if (!image) {
    std::cerr << "the term does not fit in " << cek::max_image_words
              << " words\n";
    return std::nullopt;
  }
  return cek::frame(*image);
}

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

// The next line from <fd>, without "\r\n", or nothing after the timeout.
std::optional<std::string> receive_line(int fd) {
  std::string line;
  pollfd waiting{fd, POLLIN, 0};
  while (poll(&waiting, 1, reply_timeout_ms) > 0) {
    char c = 0;
    if (read(fd, &c, 1) != 1) {
      return std::nullopt;
    }
    if (c == '\n') {
      if (!line.empty() && line.back() == '\r') {
        line.pop_back();
      }
      return line;
    }
    line += c;
  }
  return std::nullopt;
}

}  // namespace
