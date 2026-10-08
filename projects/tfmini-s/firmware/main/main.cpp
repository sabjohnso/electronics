// TFMini-S on an ESP32: find the sensor, then read its measurements over
// UART2, log them, flash the LED, and supervise the link.
//
// This file only connects hardware to the application. The flow itself is
// sensor_app (tested on the host); the UART is sensor_uart, the console is
// console_log, and the LED is status_led.

#include <indicator/led_pattern.hpp>
#include <sensor_app/session.hpp>
#include <tfmini/backoff.hpp>

#include <chrono>
#include <cstdint>

#include "console_log.hpp"
#include "esp_timer.h"
#include "sensor_uart.hpp"
#include "status_led.hpp"

namespace {

using namespace std::chrono_literals;
using indicator::Indication;

// The factory default of 100 Hz floods the console; 10 Hz is readable. The
// change is not saved, so the sensor returns to 100 Hz at power-off.
constexpr std::uint16_t kFrameRateHz = 10;

// Each version request listens for this long, so the wait between requests
// grows too. There is no attempt limit: the firmware waits for the sensor.
constexpr tfmini::BackoffPolicy kVersionBackoff{
    .initial = 100ms, .factor = 2, .cap = 5000ms};

constexpr std::chrono::milliseconds kLinkTimeout = 1000ms;
constexpr std::chrono::milliseconds kReadTimeout = 100ms;

sensor_app::SensorPort uart_port();
sensor_app::Clock esp_clock();
sensor_app::HandshakeObserver report_handshake();
sensor_app::SessionObserver report_session();

}  // namespace

extern "C" void app_main() {
  status_led::start();
  status_led::show(Indication::waiting_for_sensor);
  sensor_uart::configure();

  sensor_app::connect(uart_port(), esp_clock(), report_handshake(),
                      kVersionBackoff, kFrameRateHz);

  sensor_app::Session session(uart_port(), esp_clock(), report_session(),
                              kLinkTimeout, kReadTimeout);
  for (;;) {
    session.poll();
  }
}

namespace {

sensor_app::SensorPort uart_port() {
  return {.send = sensor_uart::send, .read = sensor_uart::read};
}

sensor_app::Clock esp_clock() {
  return [] { return std::chrono::microseconds{esp_timer_get_time()}; };
}

// Everything the application reports goes to the console. Finding the
// sensor and each measurement also show on the LED; link faults show there
// as the absence of measurement flashes.
sensor_app::HandshakeObserver report_handshake() {
  return {.sensor_found =
              [](const tfmini::FirmwareVersion& version) {
                console_log::sensor_found(version);
                status_led::show(Indication::sensor_found);
              },
          .no_reply = console_log::no_reply};
}

sensor_app::SessionObserver report_session() {
  return {.measurement =
              [](const tfmini::Measurement& m) {
                console_log::measurement(m);
                status_led::show(Indication::measurement);
              },
          .link_event =
              [](tfmini::LinkEvent event) {
                console_log::link_event(event, kLinkTimeout);
              }};
}

}  // namespace
