# The model holds blinker_tb, which sets a short half period for the tests.
verilated_model(NAME blinker_model
  TOP blinker_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/blinker.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/blinker_tb.v)

if(TARGET blinker_model)
  add_host_test(NAME blinker_tests
    SOURCES test/test_blinker.cpp
    LIBS blinker_model)
endif()
