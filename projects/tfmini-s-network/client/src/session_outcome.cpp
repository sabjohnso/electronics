#include "session_outcome.hpp"

namespace session_outcome {

using namespace tfmini_net;

Outcome after(Outcome so_far, std::span<const ClientEvent> events) {
  for (const ClientEvent& event : events) {
    if (std::holds_alternative<Joined>(event)) so_far.joined = true;
    if (const auto* r = std::get_if<Rejected>(&event);
        r && r->reason == RejectReason::unsupported_version) {
      so_far.wrong_version = true;
    }
  }
  return so_far;
}

bool should_retry(const Outcome& outcome) { return !outcome.wrong_version; }

unsigned next_attempt(const Outcome& outcome, unsigned attempt) {
  return outcome.joined ? 0 : attempt + 1;
}

}  // namespace session_outcome
