gateware_module(NAME display_spi
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/display_spi.v
  DEPENDS spi_tx)
