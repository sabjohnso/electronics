ice40_project(NAME icesugar-rgb-hard-driver
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
    ${PROJECT_SOURCE_DIR}/gateware/colour_step/src/colour_step.v
    ${PROJECT_SOURCE_DIR}/gateware/pwm/src/pwm.v
    ${PROJECT_SOURCE_DIR}/gateware/triangle/src/triangle.v
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
