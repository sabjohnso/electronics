# The model holds life_view_tb: the display path of a game of life, with
# ili9341 and display_spi on a display of 16 x 12 pixels.
verilated_model(NAME life_view_model
  TOP life_view_tb
  MODULES life_view ili9341 display_spi
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/life_view_tb.v)

if(TARGET life_view_model)
  add_host_test(NAME life_view_tests
    SOURCES test/test_life_view.cpp
    LIBS life_view_model life_test_support)
endif()
