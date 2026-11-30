# The model holds brain_cycle_engine_tb: brain_cycle_engine on a 7 x 5 torus.
verilated_model(NAME brain_cycle_engine_model
  TOP brain_cycle_engine_tb
  MODULES brain_cycle_engine
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/brain_cycle_engine_tb.v)

if(TARGET brain_cycle_engine_model)
  add_host_test(NAME brain_cycle_engine_tests
    SOURCES test/test_brain_cycle_engine.cpp
    LIBS brain_cycle_engine_model brians_brain_test_support)
endif()
