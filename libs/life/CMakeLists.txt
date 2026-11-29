# Games of life of the B/S family on a torus (libs/torus): the reference for
# gateware/life_step.
# Builds as an ESP-IDF component for firmware and as a plain CMake library,
# with its tests, on the host.
set(LIFE_SRCS
  src/grid.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${LIFE_SRCS} INCLUDE_DIRS src REQUIRES torus)
  return()
endif()

add_library(life ${LIFE_SRCS})
target_include_directories(life PUBLIC src)
target_link_libraries(life PUBLIC torus)
apply_compile_policy(life)

add_host_test(NAME life_tests
  SOURCES test/test_grid.cpp
  LIBS life torus_test_support)

# The grid generator, for the tests of gateware/life_step.
add_library(life_test_support INTERFACE)
target_include_directories(life_test_support INTERFACE test)
target_link_libraries(life_test_support INTERFACE life torus_test_support)
