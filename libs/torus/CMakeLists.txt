# A grid of cells on a torus, the neighbour count and the step of a cellular
# automaton: the shared part of libs/life, libs/wireworld and
# libs/brians_brain.  Header only.
if(ESP_PLATFORM)
  idf_component_register(INCLUDE_DIRS src)
  return()
endif()

add_library(torus INTERFACE)
target_include_directories(torus INTERFACE src)

add_host_test(NAME torus_tests
  SOURCES test/test_grid.cpp
  LIBS torus)
