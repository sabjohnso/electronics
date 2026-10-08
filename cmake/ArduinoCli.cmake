# Build, flash and monitor Arduino sketches with arduino-cli.
#
# arduino_sketch(NAME <name> DIR <sketch-dir> [LIBS <library-dir>...])
#
# Defines the targets of FirmwareTargets.cmake for the sketch in <sketch-dir>.
# The board comes from default_fqbn in <sketch-dir>/sketch.yaml.  The serial
# port comes from the cache variable <name>_PORT; when it is empty,
# arduino-cli uses default_port from sketch.yaml.
#
# arduino-cli selects a library by a header at the root of its src/
# directory, so sketches must include <lib>.h, not <lib>/<lib>.h.
#
# When arduino-cli is not found, arduino_sketch() warns and defines nothing,
# so the rest of the repository still configures.

include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/FirmwareTargets.cmake)

find_program(ARDUINO_CLI_EXECUTABLE arduino-cli)

function(arduino_sketch)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME;DIR" "LIBS")
  if(NOT EXISTS "${ARDUINO_CLI_EXECUTABLE}")
    message(WARNING "arduino-cli not found; skipping sketch ${arg_NAME}")
    return()
  endif()

  set(cli ${ARDUINO_CLI_EXECUTABLE})
  set(build_dir ${CMAKE_CURRENT_BINARY_DIR}/${arg_NAME})
  list(TRANSFORM arg_LIBS PREPEND "--library;" OUTPUT_VARIABLE library_options)
  firmware_port(port ${arg_NAME})
  if(port)
    set(port_option --port ${port})
  endif()

  firmware_targets(NAME ${arg_NAME}
    BUILD ${cli} compile --build-path ${build_dir} ${library_options} ${arg_DIR}
    FLASH ${cli} upload --input-dir ${build_dir} ${port_option} ${arg_DIR}
    MONITOR ${cli} monitor ${port_option})
endfunction()
