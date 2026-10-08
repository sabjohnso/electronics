cmake_minimum_required(VERSION 3.25)
project(arduino_cli_missing_fixture LANGUAGES NONE)

include(ArduinoCli)

arduino_sketch(NAME blink DIR ${CMAKE_CURRENT_SOURCE_DIR}/../arduino_cli/blink)

if(TARGET blink)
  message(FATAL_ERROR "arduino_sketch defined targets without arduino-cli")
endif()
