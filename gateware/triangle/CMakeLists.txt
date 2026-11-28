# The model holds triangle_tb, which sets a small range and a short step for
# the tests.
verilated_model(NAME triangle_model
  TOP triangle_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/triangle.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/triangle_tb.v)

if(TARGET triangle_model)
  add_host_test(NAME triangle_tests
    SOURCES test/test_triangle.cpp
    LIBS triangle_model)
endif()
