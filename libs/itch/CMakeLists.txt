# A subset of NASDAQ TotalView-ITCH 5.0: the messages of the order book for
# one instrument, their parse and serialization, and the frames of a 2-byte
# length.  Builds as an ESP-IDF component for firmware and as a plain CMake
# library, with its tests, on the host.
set(ITCH_SRCS
  src/message.cpp
  src/frame.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${ITCH_SRCS} INCLUDE_DIRS src)
  return()
endif()

add_library(itch ${ITCH_SRCS})
target_include_directories(itch PUBLIC src)
apply_compile_policy(itch)

add_host_test(NAME itch_tests
  SOURCES test/test_message.cpp test/test_frame.cpp
  LIBS itch)

# The message generators, for the tests of the book and the gateware.
add_library(itch_test_support INTERFACE)
target_include_directories(itch_test_support INTERFACE test)
target_link_libraries(itch_test_support INTERFACE itch)
