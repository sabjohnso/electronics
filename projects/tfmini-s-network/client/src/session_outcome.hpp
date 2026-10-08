#pragma once

// What a session's events mean for the next connection attempt.

#include <tfmini_net/client_core.hpp>

#include <span>

namespace session_outcome {

struct Outcome {
  bool joined = false;         // the server welcomed us
  bool wrong_version = false;  // the server refused our protocol version
};

// `so_far` updated with `events`.
Outcome after(Outcome so_far, std::span<const tfmini_net::ClientEvent> events);

// False only when retrying cannot help.
bool should_retry(const Outcome& outcome);

// The backoff attempt for the next connection: back to 0 after a joined
// session, otherwise one more than `attempt`.
unsigned next_attempt(const Outcome& outcome, unsigned attempt);

}  // namespace session_outcome
