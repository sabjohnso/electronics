# The model holds tick_tb, which sets a short period for the tests.
verilated_model(NAME tick_model
  TOP tick_tb
  MODULES tick
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/tick_tb.v)

if(TARGET tick_model)
  add_host_test(NAME tick_tests
    SOURCES test/test_tick.cpp
    LIBS tick_model)
endif()
