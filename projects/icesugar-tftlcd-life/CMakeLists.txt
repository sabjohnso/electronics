ice40_project(NAME icesugar-tftlcd-life
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
  MODULES
    life_engine
    life_view
    ili9341
    display_spi
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
