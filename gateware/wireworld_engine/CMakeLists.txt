# The model holds wireworld_engine_tb: wireworld_engine on a 7 x 5 torus,
# with a start memory that the test writes.
verilated_model(NAME wireworld_engine_model
  TOP wireworld_engine_tb
  MODULES wireworld_engine
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/wireworld_engine_tb.v)

if(TARGET wireworld_engine_model)
  add_host_test(NAME wireworld_engine_tests
    SOURCES test/test_wireworld_engine.cpp
    LIBS wireworld_engine_model wireworld_test_support)
endif()
