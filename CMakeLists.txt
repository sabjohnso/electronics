cmake_minimum_required(VERSION 3.25)
project(electronics LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

include(CTest)

file(STRINGS ${PROJECT_SOURCE_DIR}/tools/idf-version pinned_idf_version LIMIT_COUNT 1)
set(ESP_IDF_REQUIRED_VERSION ${pinned_idf_version}
  CACHE STRING "Required ESP-IDF version, for example v5.5.5")

file(STRINGS ${PROJECT_SOURCE_DIR}/tools/oss-cad-suite-version pinned_suite_version
  LIMIT_COUNT 1)
set(OSS_CAD_SUITE_REQUIRED_VERSION ${pinned_suite_version}
  CACHE STRING "Required OSS CAD Suite version, for example 20261128")

include(Subdirectories)
include(CompilePolicy)
include(HostTesting)
include(ArduinoCli)
include(EspIdf)
include(WifiCredentials)
include(Ice40)
include(Verilator)
include(Gateware)

# The source lists of all gateware modules, before any design uses them.
declare_gateware_modules(${PROJECT_SOURCE_DIR}/gateware)

add_each_subdirectory(libs)
add_each_subdirectory(gateware)
add_each_subdirectory(projects)

if(BUILD_TESTING)
  add_subdirectory(cmake/tests)
endif()
