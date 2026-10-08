#include <tfmini/describe.hpp>

#include <tfmini/reading.hpp>

#include <cstdio>

namespace tfmini {

namespace {

constexpr std::size_t kLineBytes = 96;

template <typename... Args>
std::string format(const char* pattern, Args... args) {
  char line[kLineBytes];
  std::snprintf(line, sizeof line, pattern, args...);
  return line;
}

}  // namespace

std::string describe(const Measurement& m) {
  const double celsius = temperature_celsius(m);
  if (is_reliable(m)) {
    return format("distance %u cm  strength %u  chip %.1f C",
                  unsigned{m.distance}, unsigned{m.strength}, celsius);
  }
  return format("distance unreliable  strength %u  chip %.1f C",
                unsigned{m.strength}, celsius);
}

std::string describe(const FirmwareVersion& version) {
  return format("TFMini-S firmware %u.%u.%u", unsigned{version.major},
                unsigned{version.minor}, unsigned{version.patch});
}

std::string describe(LinkEvent event, std::chrono::milliseconds timeout) {
  const long long ms = timeout.count();
  switch (event) {
    case LinkEvent::silent:
      return format("no data from sensor for over %lld ms; check wiring and power", ms);
    case LinkEvent::garbled:
      return format("bytes but no valid frame from sensor for over %lld ms; "
                    "check baud rate", ms);
    case LinkEvent::recovered:
      return "sensor data restored";
  }
  return "unknown link event";  // unreachable: the switch covers every event
}

}  // namespace tfmini
