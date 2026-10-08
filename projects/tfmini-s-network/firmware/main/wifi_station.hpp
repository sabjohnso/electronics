#pragma once

// The ESP32's Wi-Fi connection as a station.

namespace wifi_station {

// Joins the network and blocks until the ESP32 has an IP address.  After
// a disconnection it keeps reconnecting in the background.
void connect(const char* ssid, const char* password);

}  // namespace wifi_station
