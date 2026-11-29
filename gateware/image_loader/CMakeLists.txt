# The model holds image_loader_tb, which permits only 8 words, so that a
# test can send a frame that is too large.
verilated_model(NAME image_loader_model
  TOP image_loader_tb
  MODULES image_loader
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/image_loader_tb.v)

if(TARGET image_loader_model)
  add_host_test(NAME image_loader_tests
    SOURCES test/test_image_loader.cpp
    LIBS image_loader_model cek)
endif()
