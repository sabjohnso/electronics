#include "console_log.hpp"

#include <tfmini/describe.hpp>
#include <tfmini/reading.hpp>

#include "esp_log.h"

namespace console_log {

namespace {

constexpr const char* kTag = "tfmini";

long long ms(std::chrono::milliseconds d) { return d.count(); }

}  // namespace

void sensor_found(const tfmini::FirmwareVersion& version) {
  ESP_LOGI(kTag, "%s", tfmini::describe(version).c_str());
}

void no_reply(unsigned attempt, std::chrono::milliseconds waited) {
  ESP_LOGE(kTag,
           "no reply to firmware version request (attempt %u, waited %lld "
           "ms); check wiring and power",
           attempt, ms(waited));
}

void measurement(const tfmini::Measurement& m) {
  if (tfmini::is_reliable(m)) {
    ESP_LOGI(kTag, "%s", tfmini::describe(m).c_str());
  } else {
    ESP_LOGW(kTag, "%s", tfmini::describe(m).c_str());
  }
}

void link_event(tfmini::LinkEvent event, std::chrono::milliseconds timeout) {
  const std::string text = tfmini::describe(event, timeout);
  if (event == tfmini::LinkEvent::recovered) {
    ESP_LOGI(kTag, "%s", text.c_str());
  } else {
    ESP_LOGE(kTag, "%s", text.c_str());
  }
}

}  // namespace console_log
