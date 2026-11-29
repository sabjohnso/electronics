# Brian's Brain on a torus: the reference for gateware/brain_step.  Builds
# as an ESP-IDF component for firmware and as a plain CMake library, with
# its tests, on the host.
set(BRIANS_BRAIN_SRCS
  src/grid.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${BRIANS_BRAIN_SRCS} INCLUDE_DIRS src REQUIRES torus)
  return()
endif()

add_library(brians_brain ${BRIANS_BRAIN_SRCS})
target_include_directories(brians_brain PUBLIC src)
target_link_libraries(brians_brain PUBLIC torus)
apply_compile_policy(brians_brain)

add_host_test(NAME brians_brain_tests
  SOURCES test/test_grid.cpp
  LIBS brians_brain torus_test_support)

# The grid generator, for the tests of the Brian's Brain gateware.
add_library(brians_brain_test_support INTERFACE)
target_include_directories(brians_brain_test_support INTERFACE test)
target_link_libraries(brians_brain_test_support INTERFACE brians_brain torus_test_support)
