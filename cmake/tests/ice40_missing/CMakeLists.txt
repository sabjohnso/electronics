cmake_minimum_required(VERSION 3.25)
project(ice40_missing_fixture LANGUAGES NONE)

include(Ice40)

ice40_project(NAME blink
  TOP blink
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../ice40/blink/blink.v
  PCF ${CMAKE_CURRENT_SOURCE_DIR}/../ice40/blink/blink.pcf
  DEVICE up5k
  PACKAGE sg48)

if(TARGET blink)
  message(FATAL_ERROR "ice40_project defined targets without the OSS CAD Suite")
endif()
