verilated_model(NAME colour_counter_model
  TOP colour_counter
  MODULES colour_counter)

if(TARGET colour_counter_model)
  add_host_test(NAME colour_counter_tests
    SOURCES test/test_colour_counter.cpp
    LIBS colour_counter_model)
endif()
