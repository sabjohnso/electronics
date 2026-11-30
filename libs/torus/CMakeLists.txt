# A grid of cells on a torus, the neighbour count and the step of a cellular
# automaton: the shared part of libs/life, libs/wireworld and
# libs/brians_brain.  Header only.
if(ESP_PLATFORM)
  idf_component_register(INCLUDE_DIRS src)
  return()
endif()

add_library(torus INTERFACE)
target_include_directories(torus INTERFACE src)

# The grid generators, for the tests of the libraries that use torus.
add_library(torus_test_support INTERFACE)
target_include_directories(torus_test_support INTERFACE test)
target_link_libraries(torus_test_support INTERFACE torus)

add_host_test(NAME torus_tests
  SOURCES test/test_grid.cpp test/test_cycle.cpp
  LIBS torus_test_support)
