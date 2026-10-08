cmake_minimum_required(VERSION 3.25)
project(host_testing_fixture LANGUAGES CXX)

include(HostTesting)

add_library(adder adder/adder.cpp)
target_include_directories(adder PUBLIC adder)

add_host_test(NAME arithmetic SOURCES test_arithmetic.cpp LIBS adder)
