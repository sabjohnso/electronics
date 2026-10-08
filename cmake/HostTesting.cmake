# Unit tests that run on the development machine, using Catch2 for example
# tests and RapidCheck for property tests.
#
# add_host_test(NAME <name> SOURCES <file>... [LIBS <target>...])
#
# Builds <name> from <file>... linked against Catch2's main(), RapidCheck
# with its Catch2 integration (<rapidcheck/catch.h>), and <target>..., and
# registers each Catch2 test case with ctest.  The test follows the
# repository's compile policy (CompilePolicy.cmake).

include_guard(GLOBAL)

include(FetchContent)
include(${CMAKE_CURRENT_LIST_DIR}/CompilePolicy.cmake)

FetchContent_Declare(Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.16.0
  GIT_SHALLOW TRUE)
# RapidCheck has no releases; an archive of the pinned commit downloads no
# history.
FetchContent_Declare(rapidcheck
  URL https://github.com/emil-e/rapidcheck/archive/6e8dadfdafa3a74eabb52ead87f8787f72eccd0b.tar.gz
  URL_HASH SHA256=7ff6fb341db865f4e8e451582627f854f24c8e4d3d7301bd6c6e4ff16f885ba1)
FetchContent_MakeAvailable(Catch2 rapidcheck)

# RC_ENABLE_CATCH would also build RapidCheck's bundled Catch, whose target
# name collides with Catch2 v3.  The integration is a single header, so
# expose its include directory instead.
add_library(rapidcheck_catch INTERFACE)
target_include_directories(rapidcheck_catch INTERFACE
  ${rapidcheck_SOURCE_DIR}/extras/catch/include)
target_link_libraries(rapidcheck_catch INTERFACE rapidcheck)

include(Catch)
enable_testing()

function(add_host_test)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME" "SOURCES;LIBS")
  add_executable(${arg_NAME} ${arg_SOURCES})
  target_link_libraries(${arg_NAME} PRIVATE Catch2::Catch2WithMain rapidcheck_catch ${arg_LIBS})
  apply_compile_policy(${arg_NAME})
  catch_discover_tests(${arg_NAME})
endfunction()
