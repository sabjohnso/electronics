cmake_minimum_required(VERSION 3.25)
project(gateware_cycle_fixture LANGUAGES NONE)

include(Gateware)

declare_gateware_modules(${CMAKE_CURRENT_SOURCE_DIR}/modules)
gateware_sources(sources one)
