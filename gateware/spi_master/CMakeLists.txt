# The model holds spi_master_tb, which sets a short clock phase for the
# tests.
verilated_model(NAME spi_master_model
  TOP spi_master_tb
  MODULES spi_master
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/spi_master_tb.v)

if(TARGET spi_master_model)
  add_host_test(NAME spi_master_tests
    SOURCES test/test_spi_master.cpp
    LIBS spi_master_model)
endif()
