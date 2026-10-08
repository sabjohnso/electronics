cmake_minimum_required(VERSION 3.25)
project(wifi_credentials_fixture LANGUAGES CXX)

include(WifiCredentials)
include(CTest)

# Each case is a password that the generated header must reproduce exactly.
# The check compares the header's escaped literal with a raw literal, which
# needs no escaping.
set(quote_backslash [[p@ss\"word]])
set(semicolon [[a;b]])
set(cmake_reference [[${X}$ENV{Y}]])
set(trailing_backslash [[abc\]])
set(empty "")
set(doubled [[a\b""c\"d]])
set(cases quote_backslash semicolon cmake_reference trailing_backslash empty doubled)

set(WIFI_SSID [[my "net"\x]] CACHE STRING "" FORCE)
foreach(name IN LISTS cases)
  set(WIFI_PASSWORD "${${name}}" CACHE STRING "" FORCE)
  wifi_credentials_idf_cache(entry)
  string(REGEX REPLACE "^[A-Z_]+=" "" dir "${entry}")
  file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/${name})
  file(COPY_FILE ${dir}/wifi_credentials.h ${CMAKE_BINARY_DIR}/${name}/wifi_credentials.h)
  set(expected "${${name}}")
  file(CONFIGURE OUTPUT ${CMAKE_BINARY_DIR}/${name}/check.cpp CONTENT [[
#include <cstring>

#include "wifi_credentials.h"

int main() {
  const bool ssid_ok = std::strcmp(WIFI_SSID, R"x(my "net"\x)x") == 0;
  const bool password_ok = std::strcmp(WIFI_PASSWORD, R"x(@expected@)x") == 0;
  return ssid_ok && password_ok ? 0 : 1;
}
]] @ONLY)
  add_executable(check_${name} ${CMAKE_BINARY_DIR}/${name}/check.cpp)
  target_include_directories(check_${name} PRIVATE ${CMAKE_BINARY_DIR}/${name})
  add_test(NAME ${name} COMMAND check_${name})
endforeach()
