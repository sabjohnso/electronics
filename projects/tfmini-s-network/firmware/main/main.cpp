// TFMini-S on an ESP32, served over Wi-Fi: find the sensor, then send each
// measurement to every client by UDP and report sensor faults over each
// client's TCP session.
//
// This file only connects the parts.  The protocol is tfmini_net (tested
// on the host), the sockets are tfmini_net_sockets, the sensor flow is
// sensor_app, and the network service runs in network_task.

#include <indicator/led_pattern.hpp>
#include <sensor_app/session.hpp>
#include <tfmini/backoff.hpp>
#include <tfmini/describe.hpp>

#include <chrono>
#include <cstdint>

#include "esp_log.h"
#include "esp_timer.h"
#include "name_service.hpp"
#include "network_task.hpp"
#include "sdkconfig.h"
#include "sensor_uart.hpp"
#include "status_led.hpp"
#include "wall_clock.hpp"
#include "wifi_credentials.h"
#include "wifi_station.hpp"

namespace {

using namespace std::chrono_literals;
using indicator::Indication;

constexpr const char* kTag = "tfmini";

constexpr tfmini::BackoffPolicy kVersionBackoff{
    .initial = 100ms, .factor = 2, .cap = 5000ms};

constexpr std::chrono::milliseconds kLinkTimeout = 1000ms;
constexpr std::chrono::milliseconds kReadTimeout = 100ms;

sensor_app::SensorPort uart_port() {
  return {.send = sensor_uart::send, .read = sensor_uart::read};
}

std::chrono::microseconds device_now() {
  return std::chrono::microseconds{esp_timer_get_time()};
}

sensor_app::HandshakeObserver report_handshake() {
  return {.sensor_found =
              [](const tfmini::FirmwareVersion& version) {
                ESP_LOGI(kTag, "%s", tfmini::describe(version).c_str());
                status_led::show(Indication::sensor_found);
              },
          .no_reply =
              [](unsigned attempt, std::chrono::milliseconds waited) {
                ESP_LOGE(kTag,
                         "no reply to firmware version request (attempt %u, "
                         "waited %lld ms); check wiring and power",
                         attempt, static_cast<long long>(waited.count()));
              }};
}

// Measurements go to the clients and flash the LED; the console shows only
// link faults, so it stays readable at any frame rate.
sensor_app::SessionObserver report_session(network_task::Service network) {
  return {.measurement =
              [network](const tfmini::Measurement& m) {
                network.measurement(m, device_now(), wall_clock::now());
                status_led::show(Indication::measurement);
              },
          .link_event =
              [network](tfmini::LinkEvent event) {
                ESP_LOGW(kTag, "%s", tfmini::describe(event, kLinkTimeout).c_str());
                network.link_event(event, kLinkTimeout);
              }};
}

}  // namespace

extern "C" void app_main() {
  status_led::start();
  status_led::show(Indication::waiting_for_sensor);
  sensor_uart::configure();

  wifi_station::connect(WIFI_SSID, WIFI_PASSWORD);
  wall_clock::start(CONFIG_TFMINI_NET_NTP_SERVER);
  name_service::advertise(CONFIG_TFMINI_NET_HOSTNAME, CONFIG_TFMINI_NET_TCP_PORT);

  const tfmini::FirmwareVersion sensor =
      sensor_app::connect(uart_port(), device_now, report_handshake(), kVersionBackoff,
                          CONFIG_TFMINI_NET_FRAME_RATE_HZ);
  const network_task::Service network =
      network_task::start(CONFIG_TFMINI_NET_TCP_PORT, CONFIG_TFMINI_NET_MAX_CLIENTS, sensor);

  sensor_app::Session session(uart_port(), device_now, report_session(network), kLinkTimeout,
                              kReadTimeout);
  for (;;) {
    session.poll();
  }
}
