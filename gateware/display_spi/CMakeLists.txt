verilated_model(NAME display_spi_model
  TOP display_spi
  MODULES display_spi)

if(TARGET display_spi_model)
  add_host_test(NAME display_spi_tests
    SOURCES test/test_display_spi.cpp
    LIBS display_spi_model)
endif()
