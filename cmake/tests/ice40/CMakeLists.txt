cmake_minimum_required(VERSION 3.25)
project(ice40_fixture LANGUAGES NONE)

include(Ice40)

ice40_project(NAME blink
  TOP blink
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/blink/blink.v
  PCF ${CMAKE_CURRENT_SOURCE_DIR}/blink/blink.pcf
  DEVICE up5k
  PACKAGE sg48)
