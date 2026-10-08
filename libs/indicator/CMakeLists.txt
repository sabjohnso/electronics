# LED patterns and the scheduler that decides what an LED shows.  Builds as
# an ESP-IDF component for firmware and as a plain CMake library, with its
# tests, on the host.
set(INDICATOR_SRCS
  src/led_pattern.cpp
  src/led_scheduler.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${INDICATOR_SRCS} INCLUDE_DIRS src)
  return()
endif()

add_library(indicator ${INDICATOR_SRCS})
target_include_directories(indicator PUBLIC src)
apply_compile_policy(indicator)

add_host_test(NAME indicator_tests
  SOURCES
    test/test_led_pattern.cpp
    test/test_led_scheduler.cpp
  LIBS indicator)
