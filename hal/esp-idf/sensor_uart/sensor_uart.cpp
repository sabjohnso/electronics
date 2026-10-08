#include "sensor_uart.hpp"

#include <algorithm>

#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

namespace sensor_uart {

namespace {

constexpr const char* kTag = "sensor_uart";

constexpr uart_port_t kPort = UART_NUM_2;
constexpr int kTxPin = 17;  // to the sensor's RX
constexpr int kRxPin = 16;  // from the sensor's TX
constexpr int kBaud = 115200;
constexpr int kRxBufferBytes = 1024;

// At least one tick for any positive timeout. pdMS_TO_TICKS rounds down,
// which turns a timeout shorter than a tick (10 ms at 100 Hz) into a read
// that does not block at all.
TickType_t ticks_at_least(std::chrono::milliseconds timeout) {
  if (timeout <= std::chrono::milliseconds{0}) {
    return 0;
  }
  const auto period_ms = static_cast<long long>(portTICK_PERIOD_MS);
  return static_cast<TickType_t>((timeout.count() + period_ms - 1) / period_ms);
}

}  // namespace

void configure() {
  const uart_config_t config = {
      .baud_rate = kBaud,
      .data_bits = UART_DATA_8_BITS,
      .parity = UART_PARITY_DISABLE,
      .stop_bits = UART_STOP_BITS_1,
      .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
      .rx_flow_ctrl_thresh = 0,
      .source_clk = UART_SCLK_DEFAULT,
      .flags = {},
  };
  ESP_ERROR_CHECK(uart_driver_install(kPort, kRxBufferBytes, 0, 0, nullptr, 0));
  ESP_ERROR_CHECK(uart_param_config(kPort, &config));
  ESP_ERROR_CHECK(uart_set_pin(kPort, kTxPin, kRxPin, UART_PIN_NO_CHANGE,
                               UART_PIN_NO_CHANGE));
}

void send(std::span<const std::uint8_t> frame) {
  const int written = uart_write_bytes(kPort, frame.data(), frame.size());
  if (written != static_cast<int>(frame.size())) {
    ESP_LOGE(kTag, "command write failed (%d of %u bytes)", written,
             static_cast<unsigned>(frame.size()));
  }
}

// Returns as soon as any byte arrives, with whatever else is already
// buffered. Asking uart_read_bytes for the whole buffer would instead wait
// until it fills or the timeout expires, delaying every measurement.
std::span<const std::uint8_t> read(std::span<std::uint8_t> buffer,
                                   std::chrono::milliseconds timeout) {
  if (buffer.empty()) {
    return {};
  }
  const int first =
      uart_read_bytes(kPort, buffer.data(), 1, ticks_at_least(timeout));
  if (first <= 0) {
    if (first < 0) {
      ESP_LOGE(kTag, "UART read failed (%d)", first);
    }
    return {};
  }
  std::size_t buffered = 0;
  uart_get_buffered_data_len(kPort, &buffered);
  const std::size_t more = std::min(buffered, buffer.size() - 1);
  const int rest =
      more == 0 ? 0 : uart_read_bytes(kPort, buffer.data() + 1, more, 0);
  if (rest < 0) {
    ESP_LOGE(kTag, "UART read failed (%d)", rest);
    return buffer.first(1);
  }
  return buffer.first(1 + static_cast<std::size_t>(rest));
}

}  // namespace sensor_uart
