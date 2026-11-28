ice40_project(NAME icesugar-blink
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
    ${PROJECT_SOURCE_DIR}/gateware/blinker/src/blinker.v
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
