# The model holds order_table_tb: order_table with 16 slots and its memory.
verilated_model(NAME order_table_model
  TOP order_table_tb
  MODULES order_table
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/order_table_tb.v)

if(TARGET order_table_model)
  add_host_test(NAME order_table_tests
    SOURCES test/test_order_table.cpp
    LIBS order_table_model)
endif()
