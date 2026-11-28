ice40_project(NAME icesugar-tftlcd-hwscroll
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
    ${PROJECT_SOURCE_DIR}/gateware/colour_bars/src/colour_bars.v
    ${PROJECT_SOURCE_DIR}/gateware/ili9341/src/ili9341.v
    ${PROJECT_SOURCE_DIR}/gateware/window_writer/src/window_writer.v
    ${PROJECT_SOURCE_DIR}/gateware/ili9341_scroll/src/ili9341_scroll.v
    ${PROJECT_SOURCE_DIR}/gateware/stream_switch/src/stream_switch.v
    ${PROJECT_SOURCE_DIR}/gateware/spi_tx/src/spi_tx.v
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
