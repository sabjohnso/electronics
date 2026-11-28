verilated_model(NAME colour_bars_model
  TOP colour_bars
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/colour_bars.v)

if(TARGET colour_bars_model)
  add_host_test(NAME colour_bars_tests
    SOURCES test/test_colour_bars.cpp
    LIBS colour_bars_model)
endif()
