# The model holds brain_engine_tb: brain_engine on a 7 x 5 torus.
verilated_model(NAME brain_engine_model
  TOP brain_engine_tb
  MODULES brain_engine
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/brain_engine_tb.v)

if(TARGET brain_engine_model)
  add_host_test(NAME brain_engine_tests
    SOURCES test/test_brain_engine.cpp
    LIBS brain_engine_model brians_brain_test_support)
endif()
