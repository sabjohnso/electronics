cmake_minimum_required(VERSION 3.25)
project(arduino_cli_fixture LANGUAGES NONE)

include(ArduinoCli)

arduino_sketch(NAME blink
  DIR ${CMAKE_CURRENT_SOURCE_DIR}/blink
  LIBS ${CMAKE_CURRENT_SOURCE_DIR}/greeting)

foreach(target IN ITEMS blink blink-flash blink-monitor)
  if(NOT TARGET ${target})
    message(FATAL_ERROR "arduino_sketch did not define ${target}")
  endif()
endforeach()
