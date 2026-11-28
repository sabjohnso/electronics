cmake_minimum_required(VERSION 3.25)
project(verilator_fixture LANGUAGES CXX)

include(CompilePolicy)
include(Verilator)

verilated_model(NAME and_gate_model
  TOP and_gate
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/and_gate.v)

# The test follows the compile policy, but the headers of the model and of
# Verilator do not.
add_executable(and_gate_test and_gate_test.cpp)
target_link_libraries(and_gate_test PRIVATE and_gate_model)
apply_compile_policy(and_gate_test)

enable_testing()
add_test(NAME and_gate COMMAND and_gate_test)
