cmake_minimum_required(VERSION 3.25)
project(verilator_modules_fixture LANGUAGES CXX)

include(Gateware)
include(Verilator)

declare_gateware_modules(${CMAKE_CURRENT_SOURCE_DIR}/modules)

# The model names the module, not its Verilog file.
verilated_model(NAME and_gate_model
  TOP and_gate
  MODULES and_gate)

if(NOT TARGET and_gate_model)
  message(FATAL_ERROR "verilated_model defined no target")
endif()
