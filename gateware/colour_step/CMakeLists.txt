# The model holds colour_step_tb, which sets a short step for the tests.
verilated_model(NAME colour_step_model
  TOP colour_step_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/colour_step.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/colour_step_tb.v)

if(TARGET colour_step_model)
  add_host_test(NAME colour_step_tests
    SOURCES test/test_colour_step.cpp
    LIBS colour_step_model)
endif()
