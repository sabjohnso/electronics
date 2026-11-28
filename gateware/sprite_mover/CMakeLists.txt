# The model holds sprite_mover_tb, which sets a small area, a step that is
# not a divisor of the free space and a short period, so that the tests see
# many bounces.
verilated_model(NAME sprite_mover_model
  TOP sprite_mover_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sprite_mover.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/sprite_mover_tb.v)

if(TARGET sprite_mover_model)
  add_host_test(NAME sprite_mover_tests
    SOURCES test/test_sprite_mover.cpp
    LIBS sprite_mover_model)
endif()
