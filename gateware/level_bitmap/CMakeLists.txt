# The model holds level_bitmap_tb: level_bitmap with 8192 levels on each
# side, the size of icesugar-book.
verilated_model(NAME level_bitmap_model
  TOP level_bitmap_tb
  MODULES level_bitmap
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/level_bitmap_tb.v)

if(TARGET level_bitmap_model)
  add_host_test(NAME level_bitmap_tests
    SOURCES test/test_level_bitmap.cpp
    LIBS level_bitmap_model)
endif()
