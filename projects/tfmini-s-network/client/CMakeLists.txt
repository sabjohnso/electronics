# The Linux client: joins a tfmini-s-network server and prints what it
# sends.  The display code is a library so the tests can reach it.
add_library(tfmini_client_display src/display.cpp src/session_outcome.cpp)
target_include_directories(tfmini_client_display PUBLIC src)
target_link_libraries(tfmini_client_display PUBLIC tfmini_net)
apply_compile_policy(tfmini_client_display)

add_host_test(NAME tfmini_client_tests
  SOURCES test/test_display.cpp test/test_session_outcome.cpp
  LIBS tfmini_client_display)

add_executable(tfmini-client src/main.cpp)
target_link_libraries(tfmini-client PRIVATE tfmini_client_display tfmini_net_sockets)
apply_compile_policy(tfmini-client)
