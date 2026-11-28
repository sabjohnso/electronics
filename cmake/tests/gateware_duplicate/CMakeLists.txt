cmake_minimum_required(VERSION 3.25)
project(gateware_duplicate_fixture LANGUAGES NONE)

include(Gateware)

# Two directories declare a module with the same name.
declare_gateware_modules(${CMAKE_CURRENT_SOURCE_DIR}/modules)
