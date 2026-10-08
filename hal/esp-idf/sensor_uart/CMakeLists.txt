# The UART that connects an ESP32 to a TFMini-S.  ESP-IDF only.
idf_component_register(SRCS sensor_uart.cpp
                       INCLUDE_DIRS include
                       PRIV_REQUIRES esp_driver_uart)
