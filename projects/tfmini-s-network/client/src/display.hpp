#pragma once

// The text the client prints.  Samples read like the sensor's own console;
// every other line starts with I (information), W (warning) or E (error)
// and the client's time.

#include <tfmini_net/client_core.hpp>

#include <chrono>
#include <string>
#include <vector>

namespace display {

// "2026-10-08T14:03:12.345Z" for `since_epoch` after 1970-01-01T00:00:00Z.
std::string utc(std::chrono::microseconds since_epoch);

// The lines to print for `event`; `now` is the client's UTC time.
std::vector<std::string> lines(const tfmini_net::ClientEvent& event,
                               std::chrono::microseconds now);

}  // namespace display
