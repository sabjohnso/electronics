#pragma once

// The task that serves clients: it owns the sockets and the server core,
// and turns sensor events from its queue into samples and status reports.

#include <tfmini/frame.hpp>
#include <tfmini/link_monitor.hpp>
#include <tfmini/reply.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace network_task {

// The sensor task's handle on the network task.  Its calls never block: if
// the network task is behind, the event is dropped.
class Service {
 public:
  explicit Service(QueueHandle_t queue) : queue_(queue) {}

  void measurement(const tfmini::Measurement& m, std::chrono::microseconds device_time,
                   std::chrono::microseconds utc) const;
  void link_event(tfmini::LinkEvent event, std::chrono::milliseconds link_timeout) const;

 private:
  QueueHandle_t queue_;
};

// Starts serving on `tcp_port`.  Call once, after Wi-Fi is up.
Service start(std::uint16_t tcp_port, std::size_t max_clients,
              const tfmini::FirmwareVersion& sensor);

}  // namespace network_task
