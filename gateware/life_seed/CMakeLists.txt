# The model holds life_seed_tb: life_seed for a grid of 20 x 15 cells.
verilated_model(NAME life_seed_model
  TOP life_seed_tb
  MODULES life_seed
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/life_seed_tb.v)

if(TARGET life_seed_model)
  add_host_test(NAME life_seed_tests
    SOURCES test/test_life_seed.cpp
    LIBS life_seed_model)
endif()
