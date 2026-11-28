# Finds the OSS CAD Suite, the toolchain of the gateware (yosys, nextpnr,
# icestorm, icesprog and Verilator).
#
# oss_cad_suite_path(<out>)
#
# Sets <out> to the directory of the OSS CAD Suite, or to an empty string
# when the suite is not found.  Fails configuration when the version of the
# suite is not OSS_CAD_SUITE_REQUIRED_VERSION.
#
# Cache variables:
#   OSS_CAD_SUITE_PATH              the extracted OSS CAD Suite.  The default
#                                   is ~/opt/oss-cad-suite.
#   OSS_CAD_SUITE_REQUIRED_VERSION  for example 20261128.  Configuring fails
#                                   when the VERSION file of the suite holds
#                                   another version.

include_guard(GLOBAL)

function(oss_cad_suite_path out)
  set(OSS_CAD_SUITE_PATH $ENV{HOME}/opt/oss-cad-suite CACHE PATH
    "Extracted OSS CAD Suite")
  set(OSS_CAD_SUITE_REQUIRED_VERSION "" CACHE STRING
    "Required OSS CAD Suite version, for example 20261128")
  set(${out} "" PARENT_SCOPE)
  if(NOT EXISTS ${OSS_CAD_SUITE_PATH}/VERSION)
    return()
  endif()

  _oss_cad_suite_check_version(${OSS_CAD_SUITE_PATH} "${OSS_CAD_SUITE_REQUIRED_VERSION}")
  set(${out} ${OSS_CAD_SUITE_PATH} PARENT_SCOPE)
endfunction()

# Fails when <required> is not empty and differs from the first line of the
# VERSION file in <suite_path>.
function(_oss_cad_suite_check_version suite_path required)
  file(STRINGS ${suite_path}/VERSION found LIMIT_COUNT 1)
  if(required AND NOT found STREQUAL required)
    message(FATAL_ERROR "OSS CAD Suite ${found} at ${suite_path} does not match "
                        "the required version ${required}")
  endif()
endfunction()
