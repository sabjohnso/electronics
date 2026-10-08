# add_fixture_test must reject TESTS_FAIL without FAILURE_OUTPUT.
cmake_minimum_required(VERSION 3.25)
project(harness_needs_failure_output_fixture LANGUAGES NONE)

enable_testing()
include(${CMAKE_CURRENT_SOURCE_DIR}/../FixtureTest.cmake)

add_fixture_test(example SOURCE . BUILD TESTS_FAIL some_test)
