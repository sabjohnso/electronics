ice40_project(NAME icesugar-rgb-serial
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
    ${PROJECT_SOURCE_DIR}/gateware/uart_rx/src/uart_rx.v
    ${PROJECT_SOURCE_DIR}/gateware/colour_command/src/colour_command.v
    ${PROJECT_SOURCE_DIR}/gateware/pwm/src/pwm.v
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
