# The firmware needs Wi-Fi credentials; without them it is skipped.
wifi_credentials_idf_cache(wifi_credentials)
if(wifi_credentials)
  # Flashing at idf.py's default 460800 baud fails on the tested board's
  # CP210x USB-to-UART bridge, so flash at 115200.
  esp_idf_project(NAME tfmini-s-network
    DIR ${CMAKE_CURRENT_SOURCE_DIR}/firmware
    TARGET esp32
    FLASH_BAUD 115200
    COMPONENTS
      ${PROJECT_SOURCE_DIR}/libs/tfmini
      ${PROJECT_SOURCE_DIR}/libs/indicator
      ${PROJECT_SOURCE_DIR}/libs/sensor_app
      ${PROJECT_SOURCE_DIR}/libs/tfmini_net
      ${PROJECT_SOURCE_DIR}/libs/tfmini_net_sockets
      ${PROJECT_SOURCE_DIR}/hal/esp-idf/sensor_uart
      ${PROJECT_SOURCE_DIR}/hal/esp-idf/status_led
    IDF_CACHE ${wifi_credentials})
endif()

add_subdirectory(client)
