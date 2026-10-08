cmake_minimum_required(VERSION 3.25)
project(wifi_credentials_newline_fixture LANGUAGES NONE)

set(WIFI_SSID "network" CACHE STRING "")
set(WIFI_PASSWORD "two\nlines" CACHE STRING "")
include(WifiCredentials)

wifi_credentials_idf_cache(entry)
