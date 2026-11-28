# C++ models of Verilog modules, made by Verilator from the OSS CAD Suite,
# for tests that run on the development machine.
#
# verilated_model(NAME <name> TOP <module> [SOURCES <verilog-file>...]
#                 [MODULES <gateware-module>...])
#
# MODULES names gateware modules (Gateware.cmake).  Their Verilog files, and
# the files of the modules that they depend on, come before SOURCES.
#
# Defines the static library <name>, which holds the class V<module> that
# Verilator generates from the Verilog files, with <module> as the top
# module.  A test that links <name> includes "V<module>.h".  The headers of
# the model and of Verilator are system headers of the consumers, so a test
# that follows the compile policy (CompilePolicy.cmake) can use them.
#
# OssCadSuite.cmake finds the toolchain.  When the OSS CAD Suite is not
# found, verilated_model() warns and defines nothing.

include_guard(GLOBAL)

# verilator-config.cmake sets VERILATOR_ROOT, and the next find_package()
# would warn that it ignores <PACKAGENAME>_ROOT.  The value is the directory
# of the HINTS, so the new behavior finds the same Verilator.
if(POLICY CMP0144)
  cmake_policy(SET CMP0144 NEW)
endif()

include(${CMAKE_CURRENT_LIST_DIR}/OssCadSuite.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Gateware.cmake)

function(verilated_model)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME;TOP" "SOURCES;MODULES")
  gateware_sources(module_sources ${arg_MODULES})
  set(arg_SOURCES ${module_sources} ${arg_SOURCES})
  oss_cad_suite_path(suite)
  if(NOT suite)
    message(WARNING "OSS CAD Suite not found at ${OSS_CAD_SUITE_PATH}; skipping model ${arg_NAME}")
    return()
  endif()

  find_package(verilator REQUIRED HINTS ${suite}/share/verilator NO_DEFAULT_PATH)
  set(model_dir ${CMAKE_CURRENT_BINARY_DIR}/${arg_NAME}.verilator)
  _verilator_rerun_on_change(${model_dir} ${arg_SOURCES})
  add_library(${arg_NAME} STATIC)
  verilate(${arg_NAME}
    SOURCES ${arg_SOURCES}
    TOP_MODULE ${arg_TOP}
    PREFIX V${arg_TOP}
    DIRECTORY ${model_dir})
  set_target_properties(${arg_NAME} PROPERTIES SYSTEM TRUE)
endfunction()

# verilate() takes the list of the C++ files to compile from a run of
# Verilator at configure time, and it runs Verilator at configure time only
# when its arguments change.  The run at build time does not update the
# list.  Thus, when a change to a Verilog file makes Verilator generate one
# more file, the build does not compile that file, and the link fails.
#
# To prevent this, CMake configures again when a file in <sources>
# changes, and then removes the record of the arguments in <model_dir>
# (verilator_args.txt), which makes verilate() run Verilator again.
function(_verilator_rerun_on_change model_dir)
  set(sources ${ARGN})
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${sources})
  set(arguments_record ${model_dir}/verilator_args.txt)
  foreach(source IN LISTS sources)
    if(${source} IS_NEWER_THAN ${arguments_record})
      file(REMOVE ${arguments_record})
      break()
    endif()
  endforeach()
endfunction()
