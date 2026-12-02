# The model holds byte_fifo_tb: byte_fifo with 8 places.
verilated_model(NAME byte_fifo_model
  TOP byte_fifo_tb
  MODULES byte_fifo
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/byte_fifo_tb.v)

if(TARGET byte_fifo_model)
  add_host_test(NAME byte_fifo_tests
    SOURCES test/test_byte_fifo.cpp
    LIBS byte_fifo_model)
endif()
