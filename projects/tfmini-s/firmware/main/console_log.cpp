#include "console_log.hpp"

#include <tfmini/reading.hpp>

#include "esp_log.h"

namespace console_log {

namespace {

constexpr const char* kTag = "tfmini";

long long ms(std::chrono::milliseconds d) { return d.count(); }

}  // namespace

void sensor_found(const tfmini::FirmwareVersion& version) {
  ESP_LOGI(kTag, "TFMini-S firmware %u.%u.%u", unsigned{version.major},
           unsigned{version.minor}, unsigned{version.patch});
}

void no_reply(unsigned attempt, std::chrono::milliseconds waited) {
  ESP_LOGE(kTag,
           "no reply to firmware version request (attempt %u, waited %lld "
           "ms); check wiring and power",
           attempt, ms(waited));
}

void measurement(const tfmini::Measurement& m) {
  const float celsius = tfmini::temperature_celsius(m);
  if (tfmini::is_reliable(m)) {
    ESP_LOGI(kTag, "distance %u cm  strength %u  chip %.1f C",
             unsigned{m.distance}, unsigned{m.strength}, celsius);
  } else {
    ESP_LOGW(kTag, "distance unreliable  strength %u  chip %.1f C",
             unsigned{m.strength}, celsius);
  }
}

void link_event(tfmini::LinkEvent event, std::chrono::milliseconds timeout) {
  switch (event) {
    case tfmini::LinkEvent::silent:
      ESP_LOGE(kTag, "no data from sensor for over %lld ms; check wiring and "
               "power", ms(timeout));
      break;
    case tfmini::LinkEvent::garbled:
      ESP_LOGE(kTag, "bytes but no valid frame from sensor for over %lld ms; "
               "check baud rate", ms(timeout));
      break;
    case tfmini::LinkEvent::recovered:
      ESP_LOGI(kTag, "sensor data restored");
      break;
  }
}

}  // namespace console_log
