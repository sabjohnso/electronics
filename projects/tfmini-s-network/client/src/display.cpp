#include "display.hpp"

#include <tfmini/describe.hpp>

#include <cstdio>
#include <ctime>

namespace display {

namespace {

using namespace tfmini_net;
using Lines = std::vector<std::string>;

std::string note(char level, std::chrono::microseconds now, const std::string& text) {
  return std::string(1, level) + " " + utc(now) + "  " + text;
}

// The server's UTC time once its clock is set, otherwise its uptime.
std::string server_time(const Sample& s) {
  if (s.utc_us != 0) return utc(std::chrono::microseconds{s.utc_us});
  char text[32];
  std::snprintf(text, sizeof text, "boot+%.3fs", static_cast<double>(s.device_time_us) / 1e6);
  return text;
}

std::string reason(RejectReason r) {
  return r == RejectReason::server_full ? "server full" : "unsupported protocol version";
}

struct Describe {
  std::chrono::microseconds now;

  Lines operator()(const SampleArrived& a) const {
    Lines out;
    const std::string when = server_time(a.sample);
    if (a.missed > 0) {
      out.push_back("W " + when + "  missed " + std::to_string(a.missed) +
                    (a.missed == 1 ? " sample" : " samples"));
    }
    out.push_back(when + "  seq " + std::to_string(a.sample.sequence) + "  " +
                  tfmini::describe(a.sample.measurement));
    return out;
  }
  Lines operator()(const StatusReport& r) const {
    const char level = r.event == tfmini::LinkEvent::recovered ? 'I' : 'E';
    return {note(level, now, tfmini::describe(r.event, r.link_timeout))};
  }
  Lines operator()(const Joined& j) const {
    return {note('I', now, "joined session " + std::to_string(j.welcome.session) + "; " +
                               tfmini::describe(j.welcome.sensor))};
  }
  Lines operator()(const Rejected& r) const {
    return {note('E', now, "server rejected the session: " + reason(r.reason))};
  }
  Lines operator()(const ServerLost&) const { return {note('E', now, "lost the server")}; }
  Lines operator()(const ServerLeft&) const {
    return {note('I', now, "server ended the session")};
  }
  Lines operator()(const ProtocolError&) const {
    return {note('E', now, "server sent a malformed message")};
  }
};

}  // namespace

std::string utc(std::chrono::microseconds since_epoch) {
  const auto seconds = std::chrono::floor<std::chrono::seconds>(since_epoch);
  const auto millis =
      std::chrono::duration_cast<std::chrono::milliseconds>(since_epoch - seconds).count();
  const std::time_t t = seconds.count();
  std::tm parts{};
  gmtime_r(&t, &parts);
  char text[40];
  std::snprintf(text, sizeof text, "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
                parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday, parts.tm_hour,
                parts.tm_min, parts.tm_sec, static_cast<int>(millis));
  return text;
}

std::vector<std::string> lines(const ClientEvent& event, std::chrono::microseconds now) {
  return std::visit(Describe{now}, event);
}

}  // namespace display
