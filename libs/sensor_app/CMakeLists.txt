# The application's flow: find the sensor, then read and supervise it.  All
# hardware arrives through injected ports, so the flow is tested on the
# host.  Builds as an ESP-IDF component or, with its tests, on the host.
set(SENSOR_APP_SRCS
  src/session.cpp)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${SENSOR_APP_SRCS} INCLUDE_DIRS src
                         REQUIRES tfmini)
  return()
endif()

# tfmini and tfmini_test_support are defined in libs/tfmini; CMake resolves
# the names when it generates the build, so the order of definition does
# not matter.
add_library(sensor_app ${SENSOR_APP_SRCS})
target_include_directories(sensor_app PUBLIC src)
target_link_libraries(sensor_app PUBLIC tfmini)
apply_compile_policy(sensor_app)

add_host_test(NAME sensor_app_tests
  SOURCES test/test_session.cpp
  LIBS sensor_app tfmini_test_support)
