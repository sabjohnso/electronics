cmake_minimum_required(VERSION 3.25)
project(ice40_modules_fixture LANGUAGES NONE)

include(Gateware)
include(Ice40)

declare_gateware_modules(${CMAKE_CURRENT_SOURCE_DIR}/modules)

# The design names the module, not its Verilog file.
ice40_project(NAME blink
  TOP blink
  MODULES blink
  PCF ${CMAKE_CURRENT_SOURCE_DIR}/../ice40/blink/blink.pcf
  DEVICE up5k
  PACKAGE sg48)
