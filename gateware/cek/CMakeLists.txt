# The model holds cek_tb: the machine with an image memory and a heap.
verilated_model(NAME cek_model
  TOP cek_tb
  MODULES cek
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/test/cek_tb.v)

if(TARGET cek_model)
  add_host_test(NAME cek_gateware_tests
    SOURCES test/test_cek.cpp
    LIBS cek_model cek_test_support)
endif()
