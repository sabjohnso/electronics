cmake_minimum_required(VERSION 3.25)
project(ice40_frequency_fixture LANGUAGES NONE)

include(Ice40)

# The blink design of the ice40 fixture, with a timing target of 20 MHz.
ice40_project(NAME blink
  TOP blink
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../ice40/blink/blink.v
  PCF ${CMAKE_CURRENT_SOURCE_DIR}/../ice40/blink/blink.pcf
  DEVICE up5k
  PACKAGE sg48
  FREQUENCY 20)
