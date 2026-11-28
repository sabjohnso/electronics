# The model holds window_writer_tb, which gives each pixel the colour
# {y, x}, so that the tests can find the position of each pixel.
verilated_model(NAME window_writer_model
  TOP window_writer_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/window_writer.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/window_writer_tb.v)

if(TARGET window_writer_model)
  add_host_test(NAME window_writer_tests
    SOURCES test/test_window_writer.cpp
    LIBS window_writer_model)
endif()
