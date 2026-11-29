# A CEK (Control, Environment, Kontinuation) machine for the untyped lambda
# calculus with 16-bit integers.  The word-level machine is the
# specification of gateware/cek; the substitution evaluator is its test
# oracle.  Builds as an ESP-IDF component for firmware and as a plain CMake
# library, with its tests, on the host.
set(CEK_SRCS
  src/term.cpp
  src/image.cpp
  src/reference.cpp
  src/machine.cpp
  src/text.cpp
  src/wire.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${CEK_SRCS} INCLUDE_DIRS src)
  return()
endif()

add_library(cek ${CEK_SRCS})
target_include_directories(cek PUBLIC src)
apply_compile_policy(cek)

add_host_test(NAME cek_tests
  SOURCES
    test/test_image.cpp
    test/test_reference.cpp
    test/test_machine.cpp
    test/test_text.cpp
    test/test_wire.cpp
  LIBS cek)

# The term generators and the examples, for the tests of gateware/cek.
add_library(cek_test_support INTERFACE)
target_include_directories(cek_test_support INTERFACE test)
target_link_libraries(cek_test_support INTERFACE cek)
