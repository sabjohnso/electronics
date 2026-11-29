gateware_module(NAME life_display
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/life_display.v
  DEPENDS oscillator_seed life_engine life_view ili9341 display_spi)
