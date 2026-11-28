verilated_model(NAME bus_writer_model
  TOP bus_writer
  MODULES bus_writer)

if(TARGET bus_writer_model)
  add_host_test(NAME bus_writer_tests
    SOURCES test/test_bus_writer.cpp
    LIBS bus_writer_model)
endif()
