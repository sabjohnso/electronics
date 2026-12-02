# The model is itch_parser with the stock locate 1.
verilated_model(NAME itch_parser_model
  TOP itch_parser
  MODULES itch_parser)

if(TARGET itch_parser_model)
  add_host_test(NAME itch_parser_tests
    SOURCES test/test_itch_parser.cpp
    LIBS itch_parser_model itch_test_support)
endif()
