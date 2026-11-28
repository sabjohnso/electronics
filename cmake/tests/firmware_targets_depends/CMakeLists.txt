cmake_minimum_required(VERSION 3.25)
project(firmware_targets_depends_fixture LANGUAGES NONE)

include(FirmwareTargets)

# A toolchain that builds through a chain of files gives the last file in
# DEPENDS, and has no serial monitor.
set(image ${CMAKE_CURRENT_BINARY_DIR}/image.bin)
add_custom_command(OUTPUT ${image}
  COMMAND ${CMAKE_COMMAND} -E touch ${image})

firmware_targets(NAME board
  DEPENDS ${image}
  FLASH ${CMAKE_COMMAND} -E echo flash)

if(TARGET board-monitor)
  message(FATAL_ERROR "firmware_targets defined board-monitor without MONITOR")
endif()
