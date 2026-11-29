# The start circuit: circuit.txt, in the text form of libs/wireworld.  Its
# test checks the diodes, the gates and the period of the circuit.
add_host_test(NAME wireworld_circuit_tests
  SOURCES test/test_circuit.cpp
  LIBS wireworld)
target_compile_definitions(wireworld_circuit_tests PRIVATE
  CIRCUIT_FILE="${CMAKE_CURRENT_SOURCE_DIR}/circuit.txt")

# wireworld-rom writes the circuit as the read-only memory start_circuit.
add_executable(wireworld-rom tools/wireworld_rom.cpp)
target_link_libraries(wireworld-rom PRIVATE wireworld)
apply_compile_policy(wireworld-rom)

set(circuit_rom ${CMAKE_CURRENT_BINARY_DIR}/start_circuit.v)
add_custom_command(OUTPUT ${circuit_rom}
  COMMAND wireworld-rom ${CMAKE_CURRENT_SOURCE_DIR}/circuit.txt ${circuit_rom}
  DEPENDS wireworld-rom ${CMAKE_CURRENT_SOURCE_DIR}/circuit.txt
  COMMENT "Writing the start circuit of icesugar-tftlcd-wireworld"
  VERBATIM)

ice40_project(NAME icesugar-tftlcd-wireworld
  TOP top
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/gateware/top.v
    ${circuit_rom}
  MODULES
    wireworld_engine
    wireworld_view
    ili9341
    display_spi
  PCF ${PROJECT_SOURCE_DIR}/gateware/boards/icesugar/icesugar.pcf
  DEVICE up5k
  PACKAGE sg48)
