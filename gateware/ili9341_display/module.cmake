gateware_module(NAME ili9341_display
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/ili9341_display.v
  DEPENDS ili9341 display_spi)
