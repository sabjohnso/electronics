ice40_project(NAME icesugar-rgb-cycle
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
    ${PROJECT_SOURCE_DIR}/gateware/colour_step/src/colour_step.v
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
