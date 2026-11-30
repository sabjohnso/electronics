ice40_project(NAME icesugar-tftlcd-brain-cycle
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
  MODULES
    oscillator_seed
    brain_cycle_engine
    brain_view
    ili9341_display
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
