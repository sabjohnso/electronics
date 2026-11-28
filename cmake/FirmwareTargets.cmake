# The targets every firmware project offers, whatever its toolchain.
#
# firmware_targets(NAME <name>
#   [BUILD <command>...]     compiles the firmware (part of the default build)
#   [DEPENDS <file>...]      files that <name> needs, for a toolchain whose
#                            build is a chain of add_custom_command outputs
#   FLASH <command>...       writes it to the board; runs after BUILD
#   [MONITOR <command>...])  opens the serial monitor
#
# Defines the targets <name> and <name>-flash, and <name>-monitor when
# MONITOR is given.
#
# firmware_port(<out> <name>)
#
# Declares the cache variable <name>_PORT, the board's serial port, and sets
# <out> to its value, which is empty when the toolchain should find the port.

include_guard(GLOBAL)

function(firmware_targets)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME" "BUILD;DEPENDS;FLASH;MONITOR")
  set(build_command "")
  if(arg_BUILD)
    set(build_command COMMAND ${arg_BUILD} USES_TERMINAL)
  endif()
  add_custom_target(${arg_NAME} ALL
    ${build_command} DEPENDS ${arg_DEPENDS} VERBATIM)
  add_custom_target(${arg_NAME}-flash
    COMMAND ${arg_FLASH} DEPENDS ${arg_NAME} USES_TERMINAL VERBATIM)
  if(arg_MONITOR)
    add_custom_target(${arg_NAME}-monitor
      COMMAND ${arg_MONITOR} USES_TERMINAL VERBATIM)
  endif()
endfunction()

function(firmware_port out name)
  set(${name}_PORT "" CACHE STRING "Serial port of the board for ${name}")
  set(${out} ${${name}_PORT} PARENT_SCOPE)
endfunction()
