# The model holds book_engine_tb: book_engine with 32 slots, ladders of 64
# ticks, a capacity of 12 orders, and its two memories.
verilated_model(NAME book_engine_model
  TOP book_engine_tb
  MODULES book_engine
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/book_engine_tb.v)

if(TARGET book_engine_model)
  add_host_test(NAME book_engine_tests
    SOURCES test/test_book_engine.cpp
    LIBS book_engine_model book_test_support)
endif()
