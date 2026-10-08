# add_fixture_test must reject checks after the build when BUILD is absent.
cmake_minimum_required(VERSION 3.25)
project(harness_needs_build_fixture LANGUAGES NONE)

enable_testing()
include(${CMAKE_CURRENT_SOURCE_DIR}/../FixtureTest.cmake)

add_fixture_test(example SOURCE . TESTS_PASS some_test)
