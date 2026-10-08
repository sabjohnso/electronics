#pragma once

// The UART that connects the ESP32 to the TFMini-S.


#include <chrono>
#include <cstdint>
#include <span>

namespace sensor_uart {

// UART2 at 115200 baud: GPIO17 to the sensor's RX, GPIO16 from its TX.
void configure();

// Writes `frame`; logs an error if the driver accepts fewer bytes.
void send(std::span<const std::uint8_t> frame);

// Waits up to `timeout` for the first byte, then returns it together with
// any bytes already buffered; they occupy the front of `buffer`. Logs an error and returns nothing if the
// driver fails.
std::span<const std::uint8_t> read(std::span<std::uint8_t> buffer,
                                   std::chrono::milliseconds timeout);

}  // namespace sensor_uart
