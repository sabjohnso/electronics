# The model holds tick_divider_tb: four tick_dividers by 100, with 1, 2, 4
# and 8 quotient bits in each clock cycle.
verilated_model(NAME tick_divider_model
  TOP tick_divider_tb
  MODULES tick_divider
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/tick_divider_tb.v)

if(TARGET tick_divider_model)
  add_host_test(NAME tick_divider_tests
    SOURCES test/test_tick_divider.cpp
    LIBS tick_divider_model)
endif()
