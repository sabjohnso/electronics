cmake_minimum_required(VERSION 3.25)
project(esp_idf_cache_args_fixture LANGUAGES NONE)

include(EspIdf)

esp_idf_project(NAME hello
  DIR ${CMAKE_CURRENT_SOURCE_DIR}/../esp_idf/hello
  TARGET esp32
  IDF_CACHE GREETING_DIR=/some/dir COLOUR=blue)
