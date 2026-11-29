# The model holds life_step_tb: life_step on a 7 x 5 torus, with the memory
# of the current grid and the memory of the next grid.
verilated_model(NAME life_step_model
  TOP life_step_tb
  MODULES life_step
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/life_step_tb.v)

if(TARGET life_step_model)
  add_host_test(NAME life_step_tests
    SOURCES test/test_life_step.cpp
    LIBS life_step_model life_test_support)
endif()
