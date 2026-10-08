# The socket layer for tfmini_net: carries out the actions of the server
# and client cores on Berkeley (BSD) sockets, which both Linux and the
# ESP32's lwIP stack provide.  Builds as an ESP-IDF component for firmware
# and as a plain CMake library, with loopback tests, on the host.
set(TFMINI_NET_SOCKETS_SRCS
  src/server_sockets.cpp
  src/client_sockets.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${TFMINI_NET_SOCKETS_SRCS} INCLUDE_DIRS src
                         REQUIRES tfmini_net lwip)
  return()
endif()

add_library(tfmini_net_sockets ${TFMINI_NET_SOCKETS_SRCS})
target_include_directories(tfmini_net_sockets PUBLIC src)
target_link_libraries(tfmini_net_sockets PUBLIC tfmini_net)
apply_compile_policy(tfmini_net_sockets)

add_host_test(NAME tfmini_net_sockets_tests
  SOURCES test/test_loopback.cpp
  LIBS tfmini_net_sockets)
