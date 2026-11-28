cmake_minimum_required(VERSION 3.25)
project(verilator_source_change_fixture LANGUAGES CXX)

include(Verilator)

# verilator_source_change.cmake copies table_v1.v or table_v2.v to table.v.
verilated_model(NAME table_model
  TOP lookup
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/table.v)

add_executable(table_test table_test.cpp)
target_link_libraries(table_test PRIVATE table_model)
