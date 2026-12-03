# Build and flash Lattice iCE40 designs with the OSS CAD Suite.
#
# ice40_project(NAME <name> TOP <module> [SOURCES <verilog-file>...]
#               [MODULES <gateware-module>...]
#               PCF <pin-file> DEVICE <device> PACKAGE <package>
#               [FREQUENCY <MHz>])
#
# MODULES names gateware modules (Gateware.cmake).  Their Verilog files, and
# the files of the modules that they depend on, come before SOURCES.
#
# Synthesizes the Verilog files with yosys, places and routes the result
# with nextpnr-ice40 for <device> (for example up5k) in <package> (for
# example sg48), and packs the bitstream <name>.bin with icepack.  FREQUENCY
# is the timing target of nextpnr for each clock (its default is 12 MHz); a
# design that is slower fails the build.  Each step
# is one add_custom_command, so a build runs only the steps whose inputs
# changed.  Defines the targets <name> and <name>-flash of
# FirmwareTargets.cmake.  The target <name>-flash writes the bitstream with
# icesprog.
#
# OssCadSuite.cmake finds the toolchain.  When the OSS CAD Suite is not
# found, ice40_project() warns and defines nothing.

include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/FirmwareTargets.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/OssCadSuite.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Gateware.cmake)

function(ice40_project)
  cmake_parse_arguments(PARSE_ARGV 0 arg ""
    "NAME;TOP;PCF;DEVICE;PACKAGE;FREQUENCY" "SOURCES;MODULES")
  gateware_sources(module_sources ${arg_MODULES})
  set(arg_SOURCES ${module_sources} ${arg_SOURCES})
  oss_cad_suite_path(suite)
  if(NOT suite)
    message(WARNING "OSS CAD Suite not found at ${OSS_CAD_SUITE_PATH}; skipping project ${arg_NAME}")
    return()
  endif()

  set(bin ${suite}/bin)
  set(build_dir ${CMAKE_CURRENT_BINARY_DIR}/${arg_NAME})
  set(netlist ${build_dir}/${arg_NAME}.json)
  set(placed ${build_dir}/${arg_NAME}.asc)
  set(bitstream ${build_dir}/${arg_NAME}.bin)
  set(timing_target)
  if(arg_FREQUENCY)
    set(timing_target --freq ${arg_FREQUENCY})
  endif()

  add_custom_command(OUTPUT ${netlist}
    # The netlist path is a separate argument (-o), because yosys splits the
    # script of -p at spaces.
    COMMAND ${bin}/yosys -q -p "synth_ice40 -top ${arg_TOP}" -b json
            -o ${netlist} ${arg_SOURCES}
    DEPENDS ${arg_SOURCES}
    COMMENT "Synthesizing ${arg_NAME}"
    VERBATIM)
  add_custom_command(OUTPUT ${placed}
    COMMAND ${bin}/nextpnr-ice40 -q --${arg_DEVICE} --package ${arg_PACKAGE}
            --pcf ${arg_PCF} ${timing_target} --json ${netlist} --asc ${placed}
    DEPENDS ${netlist} ${arg_PCF}
    COMMENT "Placing and routing ${arg_NAME}"
    VERBATIM)
  add_custom_command(OUTPUT ${bitstream}
    COMMAND ${bin}/icepack ${placed} ${bitstream}
    DEPENDS ${placed}
    COMMENT "Packing the bitstream of ${arg_NAME}"
    VERBATIM)

  firmware_targets(NAME ${arg_NAME}
    DEPENDS ${bitstream}
    FLASH ${bin}/icesprog ${bitstream})
endfunction()
