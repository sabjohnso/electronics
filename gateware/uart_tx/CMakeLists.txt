# The model holds uart_tx_tb: uart_tx sends to uart_rx, both with a short
# bit time for the tests.
verilated_model(NAME uart_tx_model
  TOP uart_tx_tb
  MODULES uart_tx uart_rx
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/uart_tx_tb.v)

if(TARGET uart_tx_model)
  add_host_test(NAME uart_tx_tests
    SOURCES test/test_uart_tx.cpp
    LIBS uart_tx_model)
endif()
