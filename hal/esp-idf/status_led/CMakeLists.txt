# The blue LED of the ESP32 DevKit V1, driven by indicator patterns.
# ESP-IDF only.
idf_component_register(SRCS status_led.cpp
                       INCLUDE_DIRS include
                       REQUIRES indicator
                       PRIV_REQUIRES esp_driver_gpio)
