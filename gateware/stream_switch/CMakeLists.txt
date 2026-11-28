verilated_model(NAME stream_switch_model
  TOP stream_switch
  MODULES stream_switch)

if(TARGET stream_switch_model)
  add_host_test(NAME stream_switch_tests
    SOURCES test/test_stream_switch.cpp
    LIBS stream_switch_model)
endif()
