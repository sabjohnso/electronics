# The model holds sprite_overlay_tb, which sets a square of 4 pixels and a
# known colour for the tests.
verilated_model(NAME sprite_overlay_model
  TOP sprite_overlay_tb
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sprite_overlay.v
    ${CMAKE_CURRENT_SOURCE_DIR}/test/sprite_overlay_tb.v)

if(TARGET sprite_overlay_model)
  add_host_test(NAME sprite_overlay_tests
    SOURCES test/test_sprite_overlay.cpp
    LIBS sprite_overlay_model)
endif()
