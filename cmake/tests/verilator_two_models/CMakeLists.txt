cmake_minimum_required(VERSION 3.25)
project(verilator_two_models_fixture LANGUAGES CXX)

include(Verilator)

# The second call finds Verilator again, with VERILATOR_ROOT already set by
# the first call.
verilated_model(NAME first_model
  TOP and_gate
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../verilator/and_gate.v)
verilated_model(NAME second_model
  TOP and_gate
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../verilator/and_gate.v)
