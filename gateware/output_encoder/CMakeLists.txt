# The model is output_encoder itself.
verilated_model(NAME output_encoder_model
  TOP output_encoder
  MODULES output_encoder)

if(TARGET output_encoder_model)
  add_host_test(NAME output_encoder_tests
    SOURCES test/test_output_encoder.cpp
    LIBS output_encoder_model book_test_support)
endif()
