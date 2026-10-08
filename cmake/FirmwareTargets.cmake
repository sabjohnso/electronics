# The targets every firmware project offers, whatever its toolchain.
#
# firmware_targets(NAME <name>
#   BUILD <command>...      compiles the firmware (part of the default build)
#   FLASH <command>...      writes it to the board; runs after BUILD
#   MONITOR <command>...)   opens the serial monitor
#
# Defines the targets <name>, <name>-flash and <name>-monitor.
#
# firmware_port(<out> <name>)
#
# Declares the cache variable <name>_PORT, the board's serial port, and sets
# <out> to its value, which is empty when the toolchain should find the port.

include_guard(GLOBAL)

function(firmware_targets)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME" "BUILD;FLASH;MONITOR")
  add_custom_target(${arg_NAME} ALL
    COMMAND ${arg_BUILD} USES_TERMINAL VERBATIM)
  add_custom_target(${arg_NAME}-flash
    COMMAND ${arg_FLASH} DEPENDS ${arg_NAME} USES_TERMINAL VERBATIM)
  add_custom_target(${arg_NAME}-monitor
    COMMAND ${arg_MONITOR} USES_TERMINAL VERBATIM)
endfunction()

function(firmware_port out name)
  set(${name}_PORT "" CACHE STRING "Serial port of the board for ${name}")
  set(${out} ${${name}_PORT} PARENT_SCOPE)
endfunction()
