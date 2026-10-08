#pragma once

// One line of text for each thing the sensor reports, shared by every
// program that shows TFMini-S data to a person.

#include <tfmini/frame.hpp>
#include <tfmini/link_monitor.hpp>
#include <tfmini/reply.hpp>

#include <chrono>
#include <string>

namespace tfmini {

// "distance 269 cm  strength 5150  chip 65.0 C", or "distance unreliable
// ..." when is_reliable(m) is false.
std::string describe(const Measurement& m);

// "TFMini-S firmware 3.0.0".
std::string describe(const FirmwareVersion& version);

// The cause of the event and what to check; `timeout` is the link timeout
// that produced it.
std::string describe(LinkEvent event, std::chrono::milliseconds timeout);

}  // namespace tfmini
