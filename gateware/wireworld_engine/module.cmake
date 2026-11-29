gateware_module(NAME wireworld_engine
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/wireworld_engine.v
  DEPENDS rom_loader wireworld_step grid_engine)
