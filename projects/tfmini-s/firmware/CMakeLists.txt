cmake_minimum_required(VERSION 3.16)

# The top-level build runs idf.py with IDF_PATH set to ESP_IDF_PATH and
# passes the shared libraries in EXTRA_COMPONENT_DIRS; see cmake/EspIdf.cmake.
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(tfmini_esp32_example)
