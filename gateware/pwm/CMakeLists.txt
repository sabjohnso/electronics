# The model holds pwm_tb, which sets a short period for the tests.
verilated_model(NAME pwm_model
  TOP pwm_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/pwm.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/pwm_tb.v)

if(TARGET pwm_model)
  add_host_test(NAME pwm_tests
    SOURCES test/test_pwm.cpp
    LIBS pwm_model)
endif()
