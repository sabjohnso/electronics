#pragma once

// Small helpers shared by the server and client sockets.  Private to
// tfmini_net_sockets.

#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>

#include <chrono>
#include <cstddef>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0  // lwIP never raises SIGPIPE
#endif

namespace tfmini_net_sockets::detail {

inline timeval to_timeval(std::chrono::milliseconds timeout) {
  timeval tv{};
  tv.tv_sec = timeout.count() / 1000;
  tv.tv_usec = (timeout.count() % 1000) * 1000;
  return tv;
}

// Sends all of `size` bytes without blocking; false if the peer cannot
// take them now.
inline bool send_all(int fd, const void* data, std::size_t size) {
  const auto sent = ::send(fd, data, size, MSG_NOSIGNAL | MSG_DONTWAIT);
  return sent >= 0 && static_cast<std::size_t>(sent) == size;
}

}  // namespace tfmini_net_sockets::detail
