cmake_minimum_required(VERSION 3.25)
project(verilator_missing_fixture LANGUAGES CXX)

include(Verilator)

verilated_model(NAME and_gate_model
  TOP and_gate
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../verilator/and_gate.v)

if(TARGET and_gate_model)
  message(FATAL_ERROR "verilated_model defined a target without Verilator")
endif()
