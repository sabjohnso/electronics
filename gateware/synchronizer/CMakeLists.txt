verilated_model(NAME synchronizer_model
  TOP synchronizer
  MODULES synchronizer)

if(TARGET synchronizer_model)
  add_host_test(NAME synchronizer_tests
    SOURCES test/test_synchronizer.cpp
    LIBS synchronizer_model)
endif()
