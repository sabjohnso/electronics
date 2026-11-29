gateware_module(NAME colour_step
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/colour_step.v
  DEPENDS tick colour_counter)
