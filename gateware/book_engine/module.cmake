gateware_module(NAME book_engine
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/book_engine.v
  DEPENDS order_table price_ladder tick_divider)
