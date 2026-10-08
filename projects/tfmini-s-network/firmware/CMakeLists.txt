cmake_minimum_required(VERSION 3.16)

# The top-level build runs idf.py with IDF_PATH set to ESP_IDF_PATH, passes
# the shared libraries in EXTRA_COMPONENT_DIRS, and passes the directory of
# wifi_credentials.h in WIFI_CREDENTIALS_DIR; see cmake/EspIdf.cmake and
# cmake/WifiCredentials.cmake.
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(tfmini_network)
