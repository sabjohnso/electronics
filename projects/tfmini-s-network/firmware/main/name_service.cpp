#include "name_service.hpp"

#include "esp_log.h"
#include "mdns.h"

namespace name_service {

namespace {
constexpr const char* kTag = "mdns";
}  // namespace

void advertise(const char* hostname, std::uint16_t tcp_port) {
  esp_err_t err = mdns_init();
  if (err == ESP_OK) err = mdns_hostname_set(hostname);
  if (err == ESP_OK) err = mdns_instance_name_set("TFMini-S distance sensor");
  if (err == ESP_OK) err = mdns_service_add(nullptr, "_tfmini", "_tcp", tcp_port, nullptr, 0);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "cannot advertise %s.local: %s", hostname, esp_err_to_name(err));
    return;
  }
  ESP_LOGI(kTag, "advertising %s.local, service _tfmini._tcp on port %u", hostname,
           unsigned{tcp_port});
}

}  // namespace name_service
