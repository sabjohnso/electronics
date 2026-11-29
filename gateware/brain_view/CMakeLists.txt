# The model is brain_view with its default parameters: 60 x 80 cells of
# 4 x 4 pixels.
verilated_model(NAME brain_view_model
  TOP brain_view
  MODULES brain_view)

if(TARGET brain_view_model)
  add_host_test(NAME brain_view_tests
    SOURCES test/test_brain_view.cpp
    LIBS brain_view_model)
endif()
