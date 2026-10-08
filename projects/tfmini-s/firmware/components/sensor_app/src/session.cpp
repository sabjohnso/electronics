#include <sensor_app/session.hpp>

#include <tfmini/command.hpp>

#include <optional>
#include <utility>

namespace sensor_app {

namespace {

using std::chrono::milliseconds;

// Listens for up to `window` and returns the firmware version if a version
// reply arrives. Measurement frames and other replies are skipped.
std::optional<tfmini::FirmwareVersion> await_version(const SensorPort& sensor,
                                                     const Clock& clock,
                                                     milliseconds window) {
  tfmini::ReplyDecoder decoder;
  std::array<std::uint8_t, kReadChunkBytes> chunk{};
  const auto deadline = clock() + window;
  while (clock() < deadline) {
    const auto remaining = std::chrono::ceil<milliseconds>(deadline - clock());
    for (const auto& reply : decoder.feed(sensor.read(chunk, remaining))) {
      if (const auto version = tfmini::firmware_version(reply)) {
        return version;
      }
    }
  }
  return std::nullopt;
}

tfmini::FirmwareVersion wait_for_sensor(const SensorPort& sensor,
                                        const Clock& clock,
                                        const HandshakeObserver& observer,
                                        const tfmini::BackoffPolicy& backoff) {
  for (unsigned attempt = 0;; ++attempt) {
    const auto window = tfmini::retry_delay(backoff, attempt);
    sensor.send(tfmini::obtain_firmware_version());
    if (const auto version = await_version(sensor, clock, window)) {
      return *version;
    }
    observer.no_reply(attempt + 1, window);
  }
}

}  // namespace

tfmini::FirmwareVersion connect(const SensorPort& sensor, const Clock& clock,
                                const HandshakeObserver& observer,
                                const tfmini::BackoffPolicy& backoff,
                                std::uint16_t frame_rate_hz) {
  const auto version = wait_for_sensor(sensor, clock, observer, backoff);
  observer.sensor_found(version);
  sensor.send(tfmini::set_frame_rate(frame_rate_hz));
  return version;
}

Session::Session(SensorPort sensor, Clock clock, SessionObserver observer,
                 milliseconds link_timeout, milliseconds read_timeout)
    : sensor_(std::move(sensor)),
      clock_(std::move(clock)),
      observer_(std::move(observer)),
      read_timeout_(read_timeout),
      monitor_(link_timeout, clock_()) {}

void Session::poll() {
  const auto bytes = sensor_.read(chunk_, read_timeout_);
  const auto measurements = decoder_.feed(bytes);
  for (const auto& m : measurements) {
    observer_.measurement(m);
  }
  if (const auto event =
          monitor_.observe(clock_(), bytes.size(), measurements.size())) {
    observer_.link_event(*event);
  }
}

}  // namespace sensor_app
