# The network protocol between a TFMini-S server and its clients: control
# messages over TCP and measurement samples over UDP.  Builds as an ESP-IDF
# component for firmware and as a plain CMake library, with its tests, on
# the host.
set(TFMINI_NET_SRCS
  src/control_codec.cpp
  src/sample_codec.cpp
  src/liveness.cpp
  src/client_table.cpp
  src/server_core.cpp
  src/client_core.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${TFMINI_NET_SRCS} INCLUDE_DIRS src
                         REQUIRES tfmini)
  return()
endif()

add_library(tfmini_net ${TFMINI_NET_SRCS})
target_include_directories(tfmini_net PUBLIC src)
target_link_libraries(tfmini_net PUBLIC tfmini)
apply_compile_policy(tfmini_net)

add_host_test(NAME tfmini_net_tests
  SOURCES
    test/test_control_codec.cpp
    test/test_sample_codec.cpp
    test/test_liveness.cpp
    test/test_client_table.cpp
    test/test_server_core.cpp
    test/test_client_core.cpp
  LIBS tfmini_net tfmini_test_support)
target_include_directories(tfmini_net_tests PRIVATE test)
