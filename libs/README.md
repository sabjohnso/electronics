# Libraries

Each library is portable code with no hardware dependencies.  One library
directory serves all three build systems:

```
libs/<lib>/
├── CMakeLists.txt       # host build and ESP-IDF component (see below)
├── library.properties   # Arduino library metadata
├── src/
│   ├── <lib>.h          # public header; must sit at the root of src/
│   └── *.cpp, more headers
└── test/                # host tests, built with add_host_test()
```

`arduino-cli` selects a library by the name of a header at the root of
`src/`, so `#include <<lib>/<lib>.h>` is not found; include `<lib>.h`.
`cmake/tests/arduino_cli/greeting` is a working example.

`CMakeLists.txt` follows this pattern, so that ESP-IDF can use the same
directory as a component (listed in the project's `EXTRA_COMPONENT_DIRS`):

```cmake
if(ESP_PLATFORM)
  idf_component_register(SRCS src/<lib>.cpp INCLUDE_DIRS src)
  return()
endif()

add_library(<lib> src/<lib>.cpp)
target_include_directories(<lib> PUBLIC src)
add_host_test(NAME <lib>_tests SOURCES test/test_<lib>.cpp LIBS <lib>)
```

The top-level build adds every directory here that has a `CMakeLists.txt`.
