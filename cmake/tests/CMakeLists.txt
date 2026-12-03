# Tests for the modules in cmake/.
#
# Each fixture is a small CMake project that uses one module.  A fixture
# states its expectations as configure-time assertions, so a fixture test
# passes when the fixture configures and, where requested, builds.

include(${CMAKE_CURRENT_SOURCE_DIR}/FixtureTest.cmake)

set(FIXTURE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

add_fixture_test(subdirectories)

add_fixture_test(harness_needs_build
  CONFIGURE_ERROR "checks after the build need BUILD")
add_fixture_test(harness_needs_failure_output
  CONFIGURE_ERROR "TESTS_FAIL needs FAILURE_OUTPUT")

add_fixture_test(host_testing
  BUILD
  CACHE -DFETCHCONTENT_SOURCE_DIR_CATCH2=${catch2_SOURCE_DIR}
        -DFETCHCONTENT_SOURCE_DIR_RAPIDCHECK=${rapidcheck_SOURCE_DIR}
  TESTS_PASS "one plus one is two" "addition is commutative"
  TESTS_FAIL "addition is the identity"
  FAILURE_OUTPUT "Falsifiable after")

add_fixture_test(firmware_targets_depends
  BUILD
  BUILD_CREATES ${CMAKE_CURRENT_BINARY_DIR}/firmware_targets_depends/image.bin)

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
add_fixture_test(esp_idf_flash_baud
  GENERATED "idf\\.py [^\n]*-b 115200 flash")
add_fixture_test(esp_idf_flash_baud_override
  SOURCE esp_idf_flash_baud
  CACHE -Dhello_FLASH_BAUD=57600
  GENERATED "idf\\.py [^\n]*-b 57600 flash")
add_fixture_test(esp_idf_components
  GENERATED "idf\\.py [^\n]*\"-DEXTRA_COMPONENT_DIRS=[^\"]*/esp_idf_components/first [^\"]*/esp_idf_components/second\"")
add_fixture_test(esp_idf_cache_args
  GENERATED "idf\\.py [^\n]*-DGREETING_DIR=/some/dir -DCOLOUR=blue [^\n]*build")

add_fixture_test(esp_idf_cache_malformed
  CONFIGURE_ERROR "IDF_CACHE entry \"not an assignment\" is not NAME=value")
add_fixture_test(esp_idf_cache_malformed_without_idf
  SOURCE esp_idf_cache_malformed
  CACHE -DESP_IDF_PATH=/nonexistent/esp-idf
  CONFIGURE_ERROR "IDF_CACHE entry \"not an assignment\" is not NAME=value")

add_fixture_test(ice40
  BUILD
  BUILD_CREATES ${CMAKE_CURRENT_BINARY_DIR}/ice40/blink/blink.bin
  LABELS firmware)
add_fixture_test("ice40 path with space"
  SOURCE ice40
  BUILD
  BUILD_CREATES "${CMAKE_CURRENT_BINARY_DIR}/ice40 path with space/blink/blink.bin"
  LABELS firmware)
file(STRINGS ${PROJECT_SOURCE_DIR}/tools/oss-cad-suite-version pinned_suite
  LIMIT_COUNT 1)
add_fixture_test(ice40_version_match
  SOURCE ice40
  CACHE -DOSS_CAD_SUITE_REQUIRED_VERSION=${pinned_suite}
  LABELS firmware)
add_fixture_test(ice40_place_and_route
  SOURCE ice40
  GENERATED "nextpnr-ice40 [^\n]*--up5k --package sg48 --pcf [^\n]*/blink\\.pcf"
  LABELS firmware)
add_fixture_test(ice40_frequency
  GENERATED "nextpnr-ice40 [^\n]*--freq 20"
  LABELS firmware)
add_fixture_test(ice40_flash
  SOURCE ice40
  GENERATED "icesprog [^\n]*/blink\\.bin"
  LABELS firmware)
add_fixture_test(ice40_missing
  CACHE -DOSS_CAD_SUITE_PATH=/nonexistent/oss-cad-suite)
add_fixture_test(ice40_version_mismatch
  SOURCE ice40
  CACHE -DOSS_CAD_SUITE_REQUIRED_VERSION=00000000
  CONFIGURE_ERROR "does not match[ \n]+the[ \n]+required[ \n]+version[ \n]+00000000"
  LABELS firmware)

add_fixture_test(verilator
  BUILD
  TESTS_PASS and_gate
  LABELS firmware)
add_fixture_test(verilator_two_models
  CACHE -Werror=dev
  LABELS firmware)
add_test(NAME verilator_source_change
  COMMAND ${CMAKE_COMMAND}
          -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/verilator_source_change
          -DBINARY_DIR=${CMAKE_CURRENT_BINARY_DIR}/verilator_source_change
          -DGENERATOR=${CMAKE_GENERATOR}
          -DMODULE_PATH=${FIXTURE_MODULE_PATH}
          -P ${CMAKE_CURRENT_SOURCE_DIR}/verilator_source_change.cmake)
set_tests_properties(verilator_source_change PROPERTIES LABELS firmware)
add_fixture_test(verilator_missing
  CACHE -DOSS_CAD_SUITE_PATH=/nonexistent/oss-cad-suite)

add_fixture_test(gateware)
add_fixture_test(ice40_modules
  BUILD
  BUILD_CREATES ${CMAKE_CURRENT_BINARY_DIR}/ice40_modules/blink/blink.bin
  LABELS firmware)
add_fixture_test(verilator_modules
  BUILD
  LABELS firmware)
add_fixture_test(gateware_unknown
  CONFIGURE_ERROR "no gateware module no_such_module")
add_fixture_test(gateware_duplicate
  CONFIGURE_ERROR "gateware module twin is declared twice")
add_fixture_test(gateware_cycle
  CONFIGURE_ERROR "gateware modules depend on each other in a cycle")

add_fixture_test(wifi_credentials
  BUILD
  TESTS_PASS quote_backslash semicolon cmake_reference trailing_backslash empty doubled)
add_fixture_test(wifi_credentials_missing
  CONFIGURE_ERROR "WIFI_SSID is not set")
add_fixture_test(wifi_credentials_newline
  CONFIGURE_ERROR "WIFI_PASSWORD contains a line break")
add_fixture_test(wifi_credentials_carriage_return
  CONFIGURE_ERROR "WIFI_SSID contains a line break")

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
