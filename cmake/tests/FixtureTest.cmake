# add_fixture_test(<name>
#   [SOURCE <dir>]             fixture directory; defaults to <name>
#   [CACHE <-Dvar=value>...]   cache entries for the fixture's configure step
#   [ENVIRONMENT <VAR=value>...]
#   [CONFIGURE_ERROR <regex>]  configure must print a message matching <regex>
#   [GENERATED <regex>]        the generated build.ninja must match <regex>
#   [BUILD]                    also build the fixture
#   [BUILD_CREATES <path>]     after the build, <path> must exist
#   [BUILD_AVOIDS <path>]      after the build, <path> must not exist
#   [TESTS_PASS <test>...]     each named ctest test of the fixture must exist
#                              and pass
#   [TESTS_FAIL <test>...]     each named ctest test of the fixture must exist
#                              and fail, printing a match for FAILURE_OUTPUT
#   [FAILURE_OUTPUT <regex>]   required with TESTS_FAIL
#   [LABELS <label>...])
#
# Registers ctest tests named <name>.configure, <name>.generated,
# <name>.build, <name>.files and <name>.test.<test>.  Later steps run only
# when the earlier ones pass.  The fixture's binary directory is
# ${CMAKE_CURRENT_BINARY_DIR}/<name>.
function(add_fixture_test name)
  cmake_parse_arguments(PARSE_ARGV 1 arg
    "BUILD"
    "SOURCE;CONFIGURE_ERROR;GENERATED;BUILD_CREATES;BUILD_AVOIDS;FAILURE_OUTPUT"
    "CACHE;ENVIRONMENT;LABELS;TESTS_PASS;TESTS_FAIL")
  _fixture_check_arguments(${name})
  if(NOT arg_SOURCE)
    set(arg_SOURCE ${name})
  endif()
  set(source_dir ${CMAKE_CURRENT_SOURCE_DIR}/${arg_SOURCE})
  set(binary_dir ${CMAKE_CURRENT_BINARY_DIR}/${name})
  set(common ENVIRONMENT "${arg_ENVIRONMENT}" LABELS "${arg_LABELS}")

  _fixture_step(${name}.configure ${common}
    PROVIDES ${name}.configured
    PASS_REGEX "${arg_CONFIGURE_ERROR}"
    COMMAND ${CMAKE_COMMAND} --fresh -S ${source_dir} -B ${binary_dir}
            -G ${CMAKE_GENERATOR} -DCMAKE_MODULE_PATH=${FIXTURE_MODULE_PATH}
            ${arg_CACHE})

  if(arg_GENERATED)
    _fixture_step(${name}.generated ${common}
      REQUIRES ${name}.configured
      COMMAND ${CMAKE_COMMAND} -DFILE=${binary_dir}/build.ninja
              -DREGEX=${arg_GENERATED} -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/expect.cmake)
  endif()

  if(arg_BUILD)
    _fixture_step(${name}.build ${common}
      PROVIDES ${name}.built
      REQUIRES ${name}.configured
      COMMAND ${CMAKE_COMMAND} --build ${binary_dir})
  endif()

  if(arg_BUILD_CREATES OR arg_BUILD_AVOIDS)
    _fixture_step(${name}.files ${common}
      REQUIRES ${name}.built
      COMMAND ${CMAKE_COMMAND} -DPRESENT=${arg_BUILD_CREATES}
              -DABSENT=${arg_BUILD_AVOIDS} -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/expect.cmake)
  endif()

  foreach(test IN LISTS arg_TESTS_PASS)
    _fixture_ctest_step(${name} "${test}" ${binary_dir} ${common})
  endforeach()

  foreach(test IN LISTS arg_TESTS_FAIL)
    _fixture_ctest_step(${name} "${test}" ${binary_dir} ${common}
      FAILURE_OUTPUT "${arg_FAILURE_OUTPUT}")
  endforeach()
endfunction()

# Fails configuration when add_fixture_test's arguments, already parsed
# into arg_* variables in the caller, do not fit together.
function(_fixture_check_arguments name)
  set(post_build_checks ${arg_BUILD_CREATES} ${arg_BUILD_AVOIDS}
                        ${arg_TESTS_PASS} ${arg_TESTS_FAIL})
  if(post_build_checks AND NOT arg_BUILD)
    message(FATAL_ERROR "add_fixture_test(${name}): checks after the build need BUILD")
  endif()
  if(arg_TESTS_FAIL AND NOT arg_FAILURE_OUTPUT)
    message(FATAL_ERROR "add_fixture_test(${name}): TESTS_FAIL needs FAILURE_OUTPUT")
  endif()
endfunction()

# _fixture_ctest_step(<fixture> <test> <binary-dir>
#                     [FAILURE_OUTPUT <regex>] ...)
#
# Runs the single ctest test <test> of a built fixture.  Without
# FAILURE_OUTPUT the test must pass.  With it, ctest must report the test as
# ***Failed and then print output matching <regex>.  A test that does not
# exist fails both ways.  Remaining arguments go to _fixture_step.
function(_fixture_ctest_step fixture test binary_dir)
  cmake_parse_arguments(PARSE_ARGV 3 arg "" "FAILURE_OUTPUT" "")
  string(REGEX REPLACE "([][+.*()^$?|\\])" "\\\\\\1" escaped "${test}")
  if(DEFINED arg_FAILURE_OUTPUT)
    set(pass_regex PASS_REGEX "\\*\\*\\*Failed.*(${arg_FAILURE_OUTPUT})")
  endif()
  _fixture_step("${fixture}.test.${test}" ${arg_UNPARSED_ARGUMENTS} ${pass_regex}
    REQUIRES ${fixture}.built
    COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${binary_dir}
            --tests-regex "^${escaped}$" --no-tests=error --output-on-failure)
endfunction()

# _fixture_step(<test> [PROVIDES <fixture>] [REQUIRES <fixture>]
#               [PASS_REGEX <regex>] [ENVIRONMENT <VAR=value>...]
#               [LABELS <label>...] COMMAND <command>...)
#
# One step of a fixture test.  PROVIDES and REQUIRES name ctest fixtures,
# which order the steps.
function(_fixture_step test_name)
  cmake_parse_arguments(PARSE_ARGV 1 arg
    "" "PROVIDES;REQUIRES;PASS_REGEX" "ENVIRONMENT;LABELS;COMMAND")
  add_test(NAME ${test_name} COMMAND ${arg_COMMAND})
  set_tests_properties(${test_name} PROPERTIES
    FIXTURES_SETUP "${arg_PROVIDES}"
    FIXTURES_REQUIRED "${arg_REQUIRES}"
    ENVIRONMENT "${arg_ENVIRONMENT}"
    LABELS "${arg_LABELS}")
  if(arg_PASS_REGEX)
    set_tests_properties(${test_name} PROPERTIES
      PASS_REGULAR_EXPRESSION "${arg_PASS_REGEX}")
  endif()
endfunction()
