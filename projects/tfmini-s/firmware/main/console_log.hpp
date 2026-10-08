#pragma once

// Everything this example writes to the console.

#include <tfmini/frame.hpp>
#include <tfmini/link_monitor.hpp>
#include <tfmini/reply.hpp>

#include <chrono>

namespace console_log {

void sensor_found(const tfmini::FirmwareVersion& version);

// Attempt `attempt` (1 = the first) got no reply within `waited`.
void no_reply(unsigned attempt, std::chrono::milliseconds waited);

void measurement(const tfmini::Measurement& m);

void link_event(tfmini::LinkEvent event, std::chrono::milliseconds timeout);

}  // namespace console_log
