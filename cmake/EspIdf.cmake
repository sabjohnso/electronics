# Build, flash and monitor ESP-IDF projects with idf.py.
#
# esp_idf_project(NAME <name> DIR <project-dir> TARGET <chip>
#                 [FLASH_BAUD <baud>] [COMPONENTS <component-dir>...]
#                 [IDF_CACHE <var>=<value>...])
#
# Defines the targets of FirmwareTargets.cmake for the ESP-IDF project in
# <project-dir>, built for <chip>.  Each <component-dir>, for example a
# library under libs/, is passed to ESP-IDF in EXTRA_COMPONENT_DIRS.  Each
# IDF_CACHE entry becomes a cache variable of the project's own CMake run,
# for example the directory of a generated header.  Each
# project builds in its own directory, because ESP-IDF's project.cmake
# requires a build tree of its own.  The generated sdkconfig goes there too,
# so the source tree holds only sdkconfig.defaults.
#
# Cache variables:
#   ESP_IDF_PATH              ESP-IDF checkout; defaults to $IDF_PATH, then
#                             ~/esp/esp-idf
#   ESP_IDF_REQUIRED_VERSION  for example v5.5.5; configuring fails when
#                             ESP_IDF_PATH holds another version
#   <name>_PORT               serial port of the board; empty lets idf.py
#                             search for it
#   <name>_FLASH_BAUD         baud rate for flashing; defaults to FLASH_BAUD,
#                             and empty uses idf.py's default
#
# Like any cache variable, <name>_PORT and <name>_FLASH_BAUD keep their
# value in an existing build directory: changing FLASH_BAUD takes effect
# only in a new build directory or after -U<name>_FLASH_BAUD.
#
# The first call computes the environment that ESP-IDF's export.sh would
# set, so nobody needs to source export.sh.  When ESP-IDF is not found,
# esp_idf_project() warns and defines nothing.

include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/FirmwareTargets.cmake)

set(_esp_idf_module_dir ${CMAKE_CURRENT_LIST_DIR})

function(esp_idf_project)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "NAME;DIR;TARGET;FLASH_BAUD"
    "COMPONENTS;IDF_CACHE")
  # Check the arguments before looking for ESP-IDF, so a mistake shows even
  # where ESP-IDF is not installed.
  foreach(entry IN LISTS arg_IDF_CACHE)
    if(NOT entry MATCHES "^[A-Za-z_][A-Za-z0-9_]*=")
      message(FATAL_ERROR "IDF_CACHE entry \"${entry}\" is not NAME=value")
    endif()
  endforeach()
  _esp_idf_command(idf_py)
  if(NOT idf_py)
    message(WARNING "ESP-IDF not found at ${ESP_IDF_PATH}; skipping project ${arg_NAME}")
    return()
  endif()

  set(build_dir ${CMAKE_CURRENT_BINARY_DIR}/${arg_NAME})
  list(APPEND idf_py -C ${arg_DIR} -B ${build_dir}
    -DIDF_TARGET=${arg_TARGET} -DSDKCONFIG=${build_dir}/sdkconfig)
  if(arg_COMPONENTS)
    # ESP-IDF splits EXTRA_COMPONENT_DIRS at spaces.
    list(JOIN arg_COMPONENTS " " component_dirs)
    list(APPEND idf_py "-DEXTRA_COMPONENT_DIRS=${component_dirs}")
  endif()
  list(TRANSFORM arg_IDF_CACHE PREPEND "-D" OUTPUT_VARIABLE idf_cache_options)
  list(APPEND idf_py ${idf_cache_options})
  firmware_port(port ${arg_NAME})
  if(port)
    list(APPEND idf_py -p ${port})
  endif()
  set(${arg_NAME}_FLASH_BAUD "${arg_FLASH_BAUD}" CACHE STRING
    "Baud rate for flashing ${arg_NAME}")
  set(flash_baud_option "")
  if(${arg_NAME}_FLASH_BAUD)
    set(flash_baud_option -b ${${arg_NAME}_FLASH_BAUD})
  endif()

  firmware_targets(NAME ${arg_NAME}
    BUILD ${idf_py} build
    FLASH ${idf_py} ${flash_baud_option} flash
    MONITOR ${idf_py} monitor)
endfunction()

# Sets <out> to the command that runs idf.py in the ESP-IDF environment, or
# to nothing when ESP-IDF is not found.  The command is computed once per
# configure and stored in the global property _ESP_IDF_COMMAND.
function(_esp_idf_command out)
  get_property(computed GLOBAL PROPERTY _ESP_IDF_COMMAND SET)
  if(NOT computed)
    _esp_idf_compute_command(command)
    set_property(GLOBAL PROPERTY _ESP_IDF_COMMAND ${command})
  endif()
  get_property(command GLOBAL PROPERTY _ESP_IDF_COMMAND)
  set(${out} ${command} PARENT_SCOPE)
endfunction()

function(_esp_idf_compute_command out)
  _esp_idf_default_path(default_path)
  set(ESP_IDF_PATH ${default_path} CACHE PATH "ESP-IDF checkout")
  set(ESP_IDF_REQUIRED_VERSION "" CACHE STRING
    "Required ESP-IDF version, for example v5.5.5")
  set(${out} "" PARENT_SCOPE)
  if(NOT EXISTS ${ESP_IDF_PATH}/tools/idf.py)
    return()
  endif()

  _esp_idf_check_version(${ESP_IDF_PATH} "${ESP_IDF_REQUIRED_VERSION}")
  _esp_idf_environment(${ESP_IDF_PATH} python environment)
  set(${out}
    ${CMAKE_COMMAND} -E env ${environment} ${python} ${ESP_IDF_PATH}/tools/idf.py
    PARENT_SCOPE)
endfunction()

# Sets <out> to $IDF_PATH when it is set, and otherwise to ~/esp/esp-idf,
# the location ESP-IDF's installation guide uses.
function(_esp_idf_default_path out)
  if(DEFINED ENV{IDF_PATH})
    set(${out} $ENV{IDF_PATH} PARENT_SCOPE)
  else()
    set(${out} $ENV{HOME}/esp/esp-idf PARENT_SCOPE)
  endif()
endfunction()

# Fails when <required> is not empty and differs from the version of the
# ESP-IDF checkout in <idf_path>.
function(_esp_idf_check_version idf_path required)
  set(header ${idf_path}/components/esp_common/include/esp_idf_version.h)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${header})
  file(STRINGS ${header} defines REGEX "#define ESP_IDF_VERSION_(MAJOR|MINOR|PATCH) ")
  foreach(part IN ITEMS MAJOR MINOR PATCH)
    string(REGEX MATCH "ESP_IDF_VERSION_${part} +([0-9]+)" _ "${defines}")
    set(${part} ${CMAKE_MATCH_1})
  endforeach()
  set(found v${MAJOR}.${MINOR}.${PATCH})
  if(required AND NOT found STREQUAL required)
    message(FATAL_ERROR "ESP-IDF ${found} at ${idf_path} does not match "
                        "the required version ${required}")
  endif()
endfunction()

# Runs esp_idf_environment.py and sets <python_out> to the ESP-IDF Python
# interpreter and <environment_out> to the export.sh environment, as a list
# of VAR=value.
function(_esp_idf_environment idf_path python_out environment_out)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${idf_path}/tools/tools.json)
  execute_process(
    COMMAND ${Python3_EXECUTABLE} ${_esp_idf_module_dir}/esp_idf_environment.py ${idf_path}
    OUTPUT_VARIABLE json
    ERROR_VARIABLE error
    RESULT_VARIABLE result)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "Could not load the ESP-IDF environment:\n${error}")
  endif()

  string(JSON python GET "${json}" python)
  string(JSON count LENGTH "${json}" environment)
  math(EXPR last "${count} - 1")
  set(environment "")
  foreach(index RANGE ${last})
    string(JSON key MEMBER "${json}" environment ${index})
    string(JSON value GET "${json}" environment ${key})
    list(APPEND environment "${key}=${value}")
  endforeach()
  set(${python_out} ${python} PARENT_SCOPE)
  set(${environment_out} ${environment} PARENT_SCOPE)
endfunction()
