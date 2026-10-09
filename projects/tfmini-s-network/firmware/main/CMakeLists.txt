idf_component_register(SRCS main.cpp wifi_station.cpp wall_clock.cpp network_task.cpp
                            name_service.cpp
                       REQUIRES tfmini indicator sensor_app tfmini_net mdns
                                tfmini_net_sockets sensor_uart status_led
                                esp_timer esp_wifi esp_netif esp_event
                                nvs_flash lwip)

# wifi_credentials.h comes from the top-level build, which names its
# directory in WIFI_CREDENTIALS_DIR; see cmake/WifiCredentials.cmake.
if(NOT WIFI_CREDENTIALS_DIR)
  message(FATAL_ERROR "WIFI_CREDENTIALS_DIR is not set; build through the "
                      "repository's top-level CMake with WIFI_SSID set")
endif()
target_include_directories(${COMPONENT_LIB} PRIVATE ${WIFI_CREDENTIALS_DIR})
