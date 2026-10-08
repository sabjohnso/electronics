# Libraries

Each library is portable code with no hardware dependencies.  One library
directory serves all three build systems:

```
libs/<lib>/
├── CMakeLists.txt       # host build and ESP-IDF component (see below)
├── library.properties   # Arduino library metadata (Arduino use only)
├── src/
│   ├── <lib>.h          # header at the root of src/ (Arduino use only)
│   ├── <lib>/*.hpp      # public headers, included as <<lib>/name.hpp>
│   └── *.cpp, private headers
└── test/                # host tests, built with add_host_test()
```

`arduino-cli` selects a library by the name of a header at the root of
`src/`; only after selecting it does it add `src/` to the include path.  A
library used by an Arduino sketch therefore needs `library.properties` and
a header `src/<lib>.h`, which the sketch includes before any
`<<lib>/name.hpp>`.  `cmake/tests/arduino_cli/greeting` is a working
example.  Libraries used only by ESP-IDF projects and host tests, such as
`tfmini` and `indicator`, need neither.

`CMakeLists.txt` follows this pattern, so that ESP-IDF can use the same
directory as a component (passed to `esp_idf_project()` in `COMPONENTS`).
ESP-IDF reads the file in its own CMake run, where the modules in `cmake/`
are not loaded, so only the host branch may call them:

```cmake
if(ESP_PLATFORM)
  idf_component_register(SRCS src/<lib>.cpp INCLUDE_DIRS src)
  return()
endif()

add_library(<lib> src/<lib>.cpp)
target_include_directories(<lib> PUBLIC src)
apply_compile_policy(<lib>)
add_host_test(NAME <lib>_tests SOURCES test/test_<lib>.cpp LIBS <lib>)
```

The top-level build adds every directory here that has a `CMakeLists.txt`.
