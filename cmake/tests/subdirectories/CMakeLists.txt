cmake_minimum_required(VERSION 3.25)
project(subdirectories_fixture LANGUAGES NONE)

include(Subdirectories)

add_each_subdirectory(parent)

if(NOT TARGET with_cmake)
  message(FATAL_ERROR "add_each_subdirectory skipped parent/with_cmake")
endif()
