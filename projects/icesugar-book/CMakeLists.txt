ice40_project(NAME icesugar-book
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
  MODULES
    uart_rx
    book_pipeline
    uart_tx
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48
  FREQUENCY 21)  # the PLL clock of top.v

add_subdirectory(client)
