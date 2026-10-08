# add_fixture_test(<name>
#   [SOURCE <dir>]             fixture directory; defaults to <name>
#   [CACHE <-Dvar=value>...]   cache entries for the fixture's configure step
#   [ENVIRONMENT <VAR=value>...]
#   [CONFIGURE_ERROR <regex>]  configure must print a message matching <regex>
#   [GENERATED <regex>]        the generated build.ninja must match <regex>
#   [BUILD]                    also build the fixture
#   [BUILD_CREATES <path>]     after the build, <path> must exist
#   [BUILD_AVOIDS <path>]      after the build, <path> must not exist
#   [TESTS_OUTPUT <regex>]     also run ctest in the fixture; output must match
#   [LABELS <label>...])
#
# Registers ctest tests named <name>.configure, <name>.generated,
# <name>.build, <name>.files and <name>.test.  Later steps run only when the
# earlier ones pass.  The fixture's binary directory is
# ${CMAKE_CURRENT_BINARY_DIR}/<name>.
function(add_fixture_test name)
  cmake_parse_arguments(PARSE_ARGV 1 arg
    "BUILD"
    "SOURCE;CONFIGURE_ERROR;GENERATED;BUILD_CREATES;BUILD_AVOIDS;TESTS_OUTPUT"
    "CACHE;ENVIRONMENT;LABELS")
  if(NOT arg_SOURCE)
    set(arg_SOURCE ${name})
  endif()
  set(source_dir ${CMAKE_CURRENT_SOURCE_DIR}/${arg_SOURCE})
  set(binary_dir ${CMAKE_CURRENT_BINARY_DIR}/${name})
  set(common ENVIRONMENT "${arg_ENVIRONMENT}" LABELS "${arg_LABELS}")

  _fixture_step(${name}.configure ${common}
    PROVIDES ${name}.configured
    PASS_REGEX "${arg_CONFIGURE_ERROR}"
    COMMAND ${CMAKE_COMMAND} -S ${source_dir} -B ${binary_dir}
            -G ${CMAKE_GENERATOR} -DCMAKE_MODULE_PATH=${FIXTURE_MODULE_PATH}
            ${arg_CACHE})

  if(arg_GENERATED)
    _fixture_step(${name}.generated ${common}
      REQUIRES ${name}.configured
      COMMAND ${CMAKE_COMMAND} -DFILE=${binary_dir}/build.ninja
              -DREGEX=${arg_GENERATED} -P ${_fixture_test_dir}/expect.cmake)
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
              -DABSENT=${arg_BUILD_AVOIDS} -P ${_fixture_test_dir}/expect.cmake)
  endif()

  if(arg_TESTS_OUTPUT)
    _fixture_step(${name}.test ${common}
      REQUIRES ${name}.built
      PASS_REGEX "${arg_TESTS_OUTPUT}"
      COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${binary_dir})
  endif()
endfunction()

set(_fixture_test_dir ${CMAKE_CURRENT_LIST_DIR})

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
