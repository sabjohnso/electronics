cmake_minimum_required(VERSION 3.25)
project(wifi_credentials_missing_fixture LANGUAGES NONE)

include(WifiCredentials)

wifi_credentials_idf_cache(entry)
if(entry)
  message(FATAL_ERROR "wifi_credentials_idf_cache gave an entry without WIFI_SSID")
endif()
