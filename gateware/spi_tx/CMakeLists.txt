verilated_model(NAME spi_tx_model
  TOP spi_tx
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/spi_tx.v)

if(TARGET spi_tx_model)
  add_host_test(NAME spi_tx_tests
    SOURCES test/test_spi_tx.cpp
    LIBS spi_tx_model)
endif()
