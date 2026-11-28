# The model holds scroller_tb, which sets a step that does not divide the
# width, so that the tests see wrap-arounds that do not land on 0.
verilated_model(NAME scroller_model
  TOP scroller_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/scroller.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/scroller_tb.v)

if(TARGET scroller_model)
  add_host_test(NAME scroller_tests
    SOURCES test/test_scroller.cpp
    LIBS scroller_model)
endif()
