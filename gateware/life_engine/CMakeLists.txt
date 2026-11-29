# The model holds life_engine_tb: life_engine on a 7 x 5 torus.
verilated_model(NAME life_engine_model
  TOP life_engine_tb
  MODULES life_engine
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/life_engine_tb.v)

if(TARGET life_engine_model)
  add_host_test(NAME life_engine_tests
    SOURCES test/test_life_engine.cpp
    LIBS life_engine_model life_test_support)
endif()
