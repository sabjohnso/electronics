# Three models for the tests.  ili9341_tb sets a small display and a short
# wait.  ili9341_display_tb keeps the default display of 240 x 320 pixels
# and sets a short wait.  ili9341_repeat_tb sets REPEAT = 1 for a very small
# display.
verilated_model(NAME ili9341_model
  TOP ili9341_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ili9341.v
    ${PROJECT_SOURCE_DIR}/gateware/window_writer/src/window_writer.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/ili9341_tb.v)
verilated_model(NAME ili9341_display_model
  TOP ili9341_display_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ili9341.v
    ${PROJECT_SOURCE_DIR}/gateware/window_writer/src/window_writer.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/ili9341_display_tb.v)
verilated_model(NAME ili9341_repeat_model
  TOP ili9341_repeat_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ili9341.v
    ${PROJECT_SOURCE_DIR}/gateware/window_writer/src/window_writer.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/ili9341_repeat_tb.v)

if(TARGET ili9341_model)
  add_host_test(NAME ili9341_tests
    SOURCES test/test_ili9341.cpp
    LIBS ili9341_model)
  add_host_test(NAME ili9341_display_tests
    SOURCES test/test_ili9341_display.cpp
    LIBS ili9341_display_model)
  add_host_test(NAME ili9341_repeat_tests
    SOURCES test/test_ili9341_repeat.cpp
    LIBS ili9341_repeat_model)
endif()
