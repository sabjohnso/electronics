cmake_minimum_required(VERSION 3.25)
project(esp_idf_fixture LANGUAGES NONE)

include(EspIdf)

esp_idf_project(NAME hello DIR ${CMAKE_CURRENT_SOURCE_DIR}/hello TARGET esp32)

foreach(target IN ITEMS hello hello-flash hello-monitor)
  if(NOT TARGET ${target})
    message(FATAL_ERROR "esp_idf_project did not define ${target}")
  endif()
endforeach()
