verilated_model(NAME change_pulse_model
  TOP change_pulse
  MODULES change_pulse)

if(TARGET change_pulse_model)
  add_host_test(NAME change_pulse_tests
    SOURCES test/test_change_pulse.cpp
    LIBS change_pulse_model)
endif()
