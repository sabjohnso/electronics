# The model holds ili9341_scroll_tb, which sets a small height and a short
# period, so that the tests see the start line wrap around.
verilated_model(NAME ili9341_scroll_model
  TOP ili9341_scroll_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ili9341_scroll.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/ili9341_scroll_tb.v)

if(TARGET ili9341_scroll_model)
  add_host_test(NAME ili9341_scroll_tests
    SOURCES test/test_ili9341_scroll.cpp
    LIBS ili9341_scroll_model)
endif()
