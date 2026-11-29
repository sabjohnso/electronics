gateware_module(NAME life_engine
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/life_engine.v
  DEPENDS life_seed life_step grid_engine)
