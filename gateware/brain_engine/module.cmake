gateware_module(NAME brain_engine
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/brain_engine.v
  DEPENDS life_seed brain_step grid_engine)
