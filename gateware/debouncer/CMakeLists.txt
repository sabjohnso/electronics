# The model holds debouncer_tb, which sets a short stable time for the tests.
verilated_model(NAME debouncer_model
  TOP debouncer_tb
  MODULES debouncer
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/debouncer_tb.v)

if(TARGET debouncer_model)
  add_host_test(NAME debouncer_tests
    SOURCES test/test_debouncer.cpp
    LIBS debouncer_model)
endif()
