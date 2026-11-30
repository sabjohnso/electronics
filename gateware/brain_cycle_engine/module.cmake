gateware_module(NAME brain_cycle_engine
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/brain_cycle_engine.v
  DEPENDS brain_engine cycle_detector)
