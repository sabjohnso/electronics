# Tests for the modules in cmake/.
#
# Each fixture is a small CMake project that uses one module.  A fixture
# states its expectations as configure-time assertions, so a fixture test
# passes when the fixture configures and, where requested, builds.

include(${CMAKE_CURRENT_SOURCE_DIR}/FixtureTest.cmake)

set(FIXTURE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

add_fixture_test(subdirectories)

add_fixture_test(host_testing
  BUILD
  CACHE -DFETCHCONTENT_SOURCE_DIR_CATCH2=${catch2_SOURCE_DIR}
  TESTS_OUTPUT "Test +#1: one plus one is two \\.+ +Passed")

add_fixture_test(arduino_cli BUILD LABELS firmware)
add_fixture_test(arduino_cli_port
  SOURCE arduino_cli
  CACHE -Dblink_PORT=/dev/ttyFIXTURE
  GENERATED "arduino-cli upload [^\n]*--port /dev/ttyFIXTURE")
add_fixture_test(arduino_cli_missing
  CACHE -DARDUINO_CLI_EXECUTABLE=/nonexistent/arduino-cli)

add_fixture_test(esp_idf
  BUILD
  BUILD_CREATES ${CMAKE_CURRENT_BINARY_DIR}/esp_idf/hello/sdkconfig
  BUILD_AVOIDS ${CMAKE_CURRENT_SOURCE_DIR}/esp_idf/hello/sdkconfig
  LABELS firmware)
add_fixture_test(esp_idf_port
  SOURCE esp_idf
  CACHE -Dhello_PORT=/dev/ttyFIXTURE
  GENERATED "idf\\.py [^\n]*-p /dev/ttyFIXTURE flash")
add_fixture_test(esp_idf_missing
  CACHE -DESP_IDF_PATH=/nonexistent/esp-idf)
add_fixture_test(esp_idf_version_mismatch
  SOURCE esp_idf
  CACHE -DESP_IDF_REQUIRED_VERSION=v0.0.0
  CONFIGURE_ERROR "does not match the required version[ \n]+v0\\.0\\.0")
add_fixture_test(esp_idf_python_env_missing
  SOURCE esp_idf
  ENVIRONMENT IDF_TOOLS_PATH=${CMAKE_CURRENT_BINARY_DIR}/empty-idf-tools
  CONFIGURE_ERROR "install\\.sh")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME esp_idf_environment.python
  COMMAND ${Python3_EXECUTABLE} -m pytest -q ${CMAKE_CURRENT_SOURCE_DIR}/test_esp_idf_environment.py)
set_tests_properties(esp_idf_environment.python PROPERTIES
  ENVIRONMENT PYTHONPATH=${PROJECT_SOURCE_DIR}/cmake)
