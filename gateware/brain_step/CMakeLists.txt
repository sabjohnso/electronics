# The model holds brain_step_tb: brain_step on a 7 x 5 torus, with
# the memory of the current grid and the memory of the next grid.
verilated_model(NAME brain_step_model
  TOP brain_step_tb
  MODULES brain_step
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/brain_step_tb.v)

if(TARGET brain_step_model)
  add_host_test(NAME brain_step_tests
    SOURCES test/test_brain_step.cpp
    LIBS brain_step_model brians_brain_test_support)
endif()
