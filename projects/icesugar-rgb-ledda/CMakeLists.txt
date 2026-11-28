ice40_project(NAME icesugar-rgb-ledda
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
    ${PROJECT_SOURCE_DIR}/gateware/bus_writer/src/bus_writer.v
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
