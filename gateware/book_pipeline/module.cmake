gateware_module(NAME book_pipeline
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/book_pipeline.v
  DEPENDS byte_fifo message_framer itch_parser book_engine output_encoder)
