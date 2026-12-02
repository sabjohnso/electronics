# The order book of one instrument for the ITCH messages of libs/itch: the
# reference for the gateware of icesugar-book.  Builds as an ESP-IDF
# component for firmware and as a plain CMake library, with its tests, on
# the host.
set(BOOK_SRCS
  src/book.cpp
  src/output.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${BOOK_SRCS} INCLUDE_DIRS src REQUIRES itch)
  return()
endif()

add_library(book ${BOOK_SRCS})
target_include_directories(book PUBLIC src)
target_link_libraries(book PUBLIC itch)
apply_compile_policy(book)

add_host_test(NAME book_tests
  SOURCES test/test_book.cpp test/test_output.cpp
  LIBS book itch_test_support)

# The stream generator and the model, for the tests of the gateware.
add_library(book_test_support INTERFACE)
target_include_directories(book_test_support INTERFACE test)
target_link_libraries(book_test_support INTERFACE book itch_test_support)
