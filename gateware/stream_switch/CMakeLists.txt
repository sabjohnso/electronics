verilated_model(NAME stream_switch_model
  TOP stream_switch
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/stream_switch.v)

if(TARGET stream_switch_model)
  add_host_test(NAME stream_switch_tests
    SOURCES test/test_stream_switch.cpp
    LIBS stream_switch_model)
endif()
