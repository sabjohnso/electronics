#pragma once

// Makes the server findable by name: answers mDNS (multicast DNS) queries
// for <hostname>.local and advertises a _tfmini._tcp service on the TCP
// port, so clients need not know the ESP32's IP address.

#include <cstdint>

namespace name_service {

// Call once, after Wi-Fi is up.
void advertise(const char* hostname, std::uint16_t tcp_port);

}  // namespace name_service
