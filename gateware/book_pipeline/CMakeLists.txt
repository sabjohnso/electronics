# The model holds book_pipeline_tb: book_pipeline with 32 order slots,
# ladders of 64 ticks, a capacity of 12 orders, and its two memories.
verilated_model(NAME book_pipeline_model
  TOP book_pipeline_tb
  MODULES book_pipeline
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/book_pipeline_tb.v)

if(TARGET book_pipeline_model)
  add_host_test(NAME book_pipeline_tests
    SOURCES test/test_book_pipeline.cpp test/test_latency.cpp
    LIBS book_pipeline_model book_test_support)
endif()
