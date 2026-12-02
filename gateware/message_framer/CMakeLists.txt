# The model is message_framer itself.
verilated_model(NAME message_framer_model
  TOP message_framer
  MODULES message_framer)

if(TARGET message_framer_model)
  add_host_test(NAME message_framer_tests
    SOURCES test/test_message_framer.cpp
    LIBS message_framer_model itch_test_support)
endif()
