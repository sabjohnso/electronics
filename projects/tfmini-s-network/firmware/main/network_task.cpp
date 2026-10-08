#include "network_task.hpp"

#include <tfmini_net/server_core.hpp>
#include <tfmini_net_sockets/server_sockets.hpp>

#include <type_traits>
#include <variant>

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/task.h"

namespace network_task {

namespace {

using namespace std::chrono_literals;

constexpr const char* kTag = "server";

constexpr std::chrono::milliseconds kHeartbeatInterval = 1000ms;
constexpr std::chrono::milliseconds kHeartbeatTimeout = 3000ms;
// How long a sample can wait in the queue while the task waits on sockets.
constexpr std::chrono::milliseconds kPollTimeout = 5ms;
constexpr UBaseType_t kQueueLength = 32;
constexpr uint32_t kStackBytes = 6144;

// What the sensor task hands over.  The queue copies events byte by byte.
struct MeasurementEvent {
  tfmini::Measurement measurement;
  std::int64_t device_time_us;
  std::int64_t utc_us;
};
struct LinkEventEvent {
  tfmini::LinkEvent event;
  std::int64_t link_timeout_ms;
};
using SensorEvent = std::variant<MeasurementEvent, LinkEventEvent>;
static_assert(std::is_trivially_copyable_v<SensorEvent>);

// Everything the task needs; the task owns it for its whole life.
struct Context {
  std::uint16_t tcp_port;
  tfmini_net::ServerConfig config;
  QueueHandle_t queue;
};

std::chrono::microseconds device_now() {
  return std::chrono::microseconds{esp_timer_get_time()};
}

// Turns one queued sensor event into the core's actions.
struct ToActions {
  tfmini_net::ServerCore& core;

  std::vector<tfmini_net::ServerAction> operator()(const MeasurementEvent& e) const {
    return core.measurement(e.measurement, std::chrono::microseconds{e.device_time_us},
                            std::chrono::microseconds{e.utc_us});
  }
  std::vector<tfmini_net::ServerAction> operator()(const LinkEventEvent& e) const {
    return core.link_event(e.event, std::chrono::milliseconds{e.link_timeout_ms});
  }
};

void hand_over(QueueHandle_t queue, tfmini_net::ServerCore& core,
               tfmini_net_sockets::ServerSockets& sockets) {
  SensorEvent event;
  while (xQueueReceive(queue, &event, 0) == pdTRUE) {
    sockets.carry_out(core, std::visit(ToActions{core}, event));
  }
}

void serve(void* argument) {
  const Context& context = *static_cast<Context*>(argument);
  auto sockets = tfmini_net_sockets::ServerSockets::open(context.tcp_port);
  if (!sockets) {
    ESP_LOGE(kTag, "cannot listen on TCP port %u", unsigned{context.tcp_port});
    vTaskDelete(nullptr);
    return;
  }
  ESP_LOGI(kTag, "listening on TCP port %u", unsigned{sockets->port()});
  tfmini_net::ServerCore core(context.config);
  for (;;) {
    sockets->poll(core, kPollTimeout, device_now);
    hand_over(context.queue, core, *sockets);
    sockets->carry_out(core, core.tick(device_now()));
  }
}

}  // namespace

Service start(std::uint16_t tcp_port, std::size_t max_clients,
              const tfmini::FirmwareVersion& sensor) {
  const QueueHandle_t queue = xQueueCreate(kQueueLength, sizeof(SensorEvent));
  // Never freed: the task runs until the board resets.
  auto* context = new Context{.tcp_port = tcp_port,
                              .config = {.capacity = max_clients,
                                         .heartbeat_interval = kHeartbeatInterval,
                                         .heartbeat_timeout = kHeartbeatTimeout,
                                         .first_session = esp_random(),
                                         .sensor = sensor},
                              .queue = queue};
  xTaskCreate(serve, "network", kStackBytes, context, tskIDLE_PRIORITY + 2, nullptr);
  return Service(queue);
}

void Service::measurement(const tfmini::Measurement& m, std::chrono::microseconds device_time,
                          std::chrono::microseconds utc) const {
  const SensorEvent event =
      MeasurementEvent{.measurement = m, .device_time_us = device_time.count(),
                       .utc_us = utc.count()};
  xQueueSend(queue_, &event, 0);
}

void Service::link_event(tfmini::LinkEvent event, std::chrono::milliseconds link_timeout) const {
  const SensorEvent queued = LinkEventEvent{.event = event, .link_timeout_ms = link_timeout.count()};
  xQueueSend(queue_, &queued, 0);
}

}  // namespace network_task
