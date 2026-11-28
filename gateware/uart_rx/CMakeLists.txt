# The model holds uart_rx_tb, which sets a short bit time for the tests.
verilated_model(NAME uart_rx_model
  TOP uart_rx_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/uart_rx.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/uart_rx_tb.v)

if(TARGET uart_rx_model)
  add_host_test(NAME uart_rx_tests
    SOURCES test/test_uart_rx.cpp
    LIBS uart_rx_model)
endif()
