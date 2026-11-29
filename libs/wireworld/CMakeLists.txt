# Wireworld on a torus: the reference for gateware/wireworld_step.  Builds as
# an ESP-IDF component for firmware and as a plain CMake library, with its
# tests, on the host.
set(WIREWORLD_SRCS
  src/grid.cpp
  src/text.cpp
  src/rom.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${WIREWORLD_SRCS} INCLUDE_DIRS src REQUIRES torus)
  return()
endif()

add_library(wireworld ${WIREWORLD_SRCS})
target_include_directories(wireworld PUBLIC src)
target_link_libraries(wireworld PUBLIC torus)
apply_compile_policy(wireworld)

add_host_test(NAME wireworld_tests
  SOURCES test/test_grid.cpp test/test_text.cpp test/test_rom.cpp
  LIBS wireworld torus_test_support)

# The grid generator, for the tests of the Wireworld gateware.
add_library(wireworld_test_support INTERFACE)
target_include_directories(wireworld_test_support INTERFACE test)
target_link_libraries(wireworld_test_support INTERFACE wireworld torus_test_support)
