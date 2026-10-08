cmake_minimum_required(VERSION 3.25)
project(electronics LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

include(CTest)

file(STRINGS ${PROJECT_SOURCE_DIR}/tools/idf-version pinned_idf_version LIMIT_COUNT 1)
set(ESP_IDF_REQUIRED_VERSION ${pinned_idf_version}
  CACHE STRING "Required ESP-IDF version, for example v5.5.5")

include(Subdirectories)
include(CompilePolicy)
include(HostTesting)
include(ArduinoCli)
include(EspIdf)
include(WifiCredentials)

add_each_subdirectory(libs)
add_each_subdirectory(projects)

if(BUILD_TESTING)
  add_subdirectory(cmake/tests)
endif()
