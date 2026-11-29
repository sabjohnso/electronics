# The model holds oscillator_seed_tb, which counts over 4 periods.
verilated_model(NAME oscillator_seed_model
  TOP oscillator_seed_tb
  MODULES oscillator_seed
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/oscillator_seed_tb.v)

if(TARGET oscillator_seed_model)
  add_host_test(NAME oscillator_seed_tests
    SOURCES test/test_oscillator_seed.cpp
    LIBS oscillator_seed_model)
endif()
