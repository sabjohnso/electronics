verilated_model(NAME colour_command_model
  TOP colour_command
  MODULES colour_command)

if(TARGET colour_command_model)
  add_host_test(NAME colour_command_tests
    SOURCES test/test_colour_command.cpp
    LIBS colour_command_model)
endif()
