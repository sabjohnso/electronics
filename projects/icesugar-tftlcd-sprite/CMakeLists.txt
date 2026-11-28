ice40_project(NAME icesugar-tftlcd-sprite
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
  MODULES
    colour_bars
    sprite_overlay
    ili9341
    sprite_mover
    stream_switch
    display_spi
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
