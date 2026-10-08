cmake_minimum_required(VERSION 3.25)
project(wifi_credentials_carriage_return_fixture LANGUAGES NONE)

set(WIFI_SSID "net\rwork" CACHE STRING "")
include(WifiCredentials)

wifi_credentials_idf_cache(entry)
