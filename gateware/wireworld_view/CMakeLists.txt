# The model is wireworld_view with its default parameters: 60 x 80 cells of
# 4 x 4 pixels.
verilated_model(NAME wireworld_view_model
  TOP wireworld_view
  MODULES wireworld_view)

if(TARGET wireworld_view_model)
  add_host_test(NAME wireworld_view_tests
    SOURCES test/test_wireworld_view.cpp
    LIBS wireworld_view_model)
endif()
