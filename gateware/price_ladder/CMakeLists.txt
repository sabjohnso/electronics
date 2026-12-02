# The model holds price_ladder_tb: price_ladder with ladders of 16 ticks
# and its memory.
verilated_model(NAME price_ladder_model
  TOP price_ladder_tb
  MODULES price_ladder
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/price_ladder_tb.v)

if(TARGET price_ladder_model)
  add_host_test(NAME price_ladder_tests
    SOURCES test/test_price_ladder.cpp
    LIBS price_ladder_model)
endif()
