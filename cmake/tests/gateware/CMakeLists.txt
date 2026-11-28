cmake_minimum_required(VERSION 3.25)
project(gateware_fixture LANGUAGES NONE)

include(Gateware)

# alpha depends on beta, and gamma on alpha and beta.  The names sort so
# that gamma comes last, but alpha comes before beta.
declare_gateware_modules(${CMAKE_CURRENT_SOURCE_DIR}/modules)

set(modules ${CMAKE_CURRENT_SOURCE_DIR}/modules)

gateware_sources(gamma_sources gamma)
set(expected ${modules}/beta/beta.v ${modules}/alpha/alpha.v ${modules}/gamma/gamma.v)
if(NOT gamma_sources STREQUAL expected)
  message(FATAL_ERROR "gamma: ${gamma_sources}, expected ${expected}")
endif()

gateware_sources(two_sources beta alpha)
set(expected ${modules}/beta/beta.v ${modules}/alpha/alpha.v)
if(NOT two_sources STREQUAL expected)
  message(FATAL_ERROR "beta alpha: ${two_sources}, expected ${expected}")
endif()
