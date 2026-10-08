# Benewake TFMini-S protocol: frames, decoders, commands, backoff and link
# monitoring.  Builds as an ESP-IDF component for firmware and as a plain
# CMake library, with its tests, on the host.
set(TFMINI_SRCS
  src/frame.cpp
  src/stream_decoder.cpp
  src/reading.cpp
  src/command.cpp
  src/reply.cpp
  src/backoff.cpp
  src/link_monitor.cpp
  src/describe.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${TFMINI_SRCS} INCLUDE_DIRS src)
  return()
endif()

add_library(tfmini ${TFMINI_SRCS})
target_include_directories(tfmini PUBLIC src)
apply_compile_policy(tfmini)

# RapidCheck generators for tfmini types, shared with the tests of code
# that uses tfmini.
add_library(tfmini_test_support INTERFACE)
target_include_directories(tfmini_test_support INTERFACE test)
target_link_libraries(tfmini_test_support INTERFACE tfmini rapidcheck_catch)

add_host_test(NAME tfmini_tests
  SOURCES
    test/test_frame.cpp
    test/test_stream.cpp
    test/test_reading.cpp
    test/test_command.cpp
    test/test_reply.cpp
    test/test_backoff.cpp
    test/test_link_monitor.cpp
    test/test_describe.cpp
  LIBS tfmini tfmini_test_support)
