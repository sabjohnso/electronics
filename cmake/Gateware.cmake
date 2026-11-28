# Source lists of gateware modules, so that a design names the modules that
# it uses and not the Verilog files of their dependencies.
#
# declare_gateware_modules(<dir>)
#
# Includes <dir>/<module>/module.cmake for each subdirectory of <dir> that
# has one.  Call it before any use of gateware_sources(), so that the order
# of the directories does not matter.
#
# gateware_module(NAME <name> SOURCES <verilog-file>... [DEPENDS <name>...])
#
# Declares the module <name>: its own Verilog files and the modules that it
# uses.  module.cmake calls it, with the files relative to
# ${CMAKE_CURRENT_LIST_DIR}.  Fails configuration when another file already
# declared a module with the same name.
#
# gateware_sources(<out> <name>...)
#
# Sets <out> to the Verilog files of the modules <name>... and of all the
# modules that they depend on.  Each file of a dependency comes before the
# files of the modules that use it, and each file comes only once.  Fails
# configuration for an unknown module or a cycle of dependencies.

include_guard(GLOBAL)

function(declare_gateware_modules dir)
  file(GLOB declarations ${dir}/*/module.cmake)
  foreach(declaration IN LISTS declarations)
    include(${declaration})
  endforeach()
endfunction()

function(gateware_module)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME" "SOURCES;DEPENDS")
  get_property(earlier GLOBAL PROPERTY _GATEWARE_${arg_NAME}_DECLARED)
  if(earlier)
    message(FATAL_ERROR "gateware module ${arg_NAME} is declared twice: in "
                        "${earlier} and in ${CMAKE_CURRENT_LIST_FILE}")
  endif()
  set_property(GLOBAL PROPERTY _GATEWARE_${arg_NAME}_DECLARED
    ${CMAKE_CURRENT_LIST_FILE})
  set_property(GLOBAL PROPERTY _GATEWARE_${arg_NAME}_SOURCES ${arg_SOURCES})
  set_property(GLOBAL PROPERTY _GATEWARE_${arg_NAME}_DEPENDS ${arg_DEPENDS})
endfunction()

function(gateware_sources out)
  set(sources "")
  set(done "")
  foreach(name IN LISTS ARGN)
    _gateware_visit(${name} "" sources done)
  endforeach()
  set(${out} ${sources} PARENT_SCOPE)
endfunction()

# Depth-first walk: appends the files of <name>, after the files of its
# dependencies, to the list in <sources_var>.  <path> holds the modules on
# the way to <name>, to find cycles.  <done_var> holds the modules that are
# already in the list.
function(_gateware_visit name path sources_var done_var)
  set(sources ${${sources_var}})
  set(done ${${done_var}})
  if(name IN_LIST done)
    return()
  endif()
  if(name IN_LIST path)
    message(FATAL_ERROR "gateware modules depend on each other in a cycle: "
                        "${path};${name}")
  endif()
  get_property(declared GLOBAL PROPERTY _GATEWARE_${name}_DECLARED)
  if(NOT declared)
    message(FATAL_ERROR "no gateware module ${name}")
  endif()

  get_property(depends GLOBAL PROPERTY _GATEWARE_${name}_DEPENDS)
  foreach(dependency IN LISTS depends)
    _gateware_visit(${dependency} "${path};${name}" sources done)
  endforeach()
  get_property(own GLOBAL PROPERTY _GATEWARE_${name}_SOURCES)
  list(APPEND sources ${own})
  list(APPEND done ${name})
  set(${sources_var} ${sources} PARENT_SCOPE)
  set(${done_var} ${done} PARENT_SCOPE)
endfunction()
