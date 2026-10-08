# Unit tests that run on the development machine, using Catch2.
#
# add_host_test(NAME <name> SOURCES <file>... [LIBS <target>...])
#
# Builds <name> from <file>... linked against Catch2's main() and
# <target>..., and registers each Catch2 test case with ctest.

include_guard(GLOBAL)

include(FetchContent)

FetchContent_Declare(Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.16.0
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

include(Catch)
enable_testing()

function(add_host_test)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME" "SOURCES;LIBS")
  add_executable(${arg_NAME} ${arg_SOURCES})
  target_link_libraries(${arg_NAME} PRIVATE Catch2::Catch2WithMain ${arg_LIBS})
  catch_discover_tests(${arg_NAME})
endfunction()
