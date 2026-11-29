verilated_model(NAME outcome_text_model
  TOP outcome_text
  MODULES outcome_text)

if(TARGET outcome_text_model)
  add_host_test(NAME outcome_text_tests
    SOURCES test/test_outcome_text.cpp
    LIBS outcome_text_model cek_test_support)
endif()
