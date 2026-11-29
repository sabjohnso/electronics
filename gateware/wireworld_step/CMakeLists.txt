# The model holds wireworld_step_tb: wireworld_step on a 7 x 5 torus, with
# the memory of the current grid and the memory of the next grid.
verilated_model(NAME wireworld_step_model
  TOP wireworld_step_tb
  MODULES wireworld_step
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/wireworld_step_tb.v)

if(TARGET wireworld_step_model)
  add_host_test(NAME wireworld_step_tests
    SOURCES test/test_wireworld_step.cpp
    LIBS wireworld_step_model wireworld_test_support)
endif()
