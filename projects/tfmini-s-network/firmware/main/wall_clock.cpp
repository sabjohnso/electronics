#include "wall_clock.hpp"

#include <sys/time.h>

#include "esp_log.h"
#include "esp_netif_sntp.h"

namespace wall_clock {

namespace {

constexpr const char* kTag = "clock";

volatile bool synchronized = false;

void on_sync(timeval*) {
  if (!synchronized) ESP_LOGI(kTag, "time synchronized");
  synchronized = true;
}

}  // namespace

void start(const char* server) {
  esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG(server);
  config.sync_cb = on_sync;
  esp_netif_sntp_init(&config);
}

std::chrono::microseconds now() {
  if (!synchronized) return std::chrono::microseconds{0};
  timeval tv{};
  gettimeofday(&tv, nullptr);
  return std::chrono::seconds{tv.tv_sec} + std::chrono::microseconds{tv.tv_usec};
}

}  // namespace wall_clock
