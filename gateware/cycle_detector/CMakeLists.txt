# The model holds cycle_detector_tb: cycle_detector for grids of 7 x 5 cells
# of 2 bits.
verilated_model(NAME cycle_detector_model
  TOP cycle_detector_tb
  MODULES cycle_detector
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/cycle_detector_tb.v)

if(TARGET cycle_detector_model)
  add_host_test(NAME cycle_detector_tests
    SOURCES test/test_cycle_detector.cpp
    LIBS cycle_detector_model brians_brain_test_support)
endif()
