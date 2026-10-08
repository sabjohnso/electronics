# Projects

One directory per project.  The top-level build adds every project that
has a `CMakeLists.txt`.

```
projects/<project>/
├── CMakeLists.txt   # registers the firmware with the top-level build
├── README.md        # purpose, board, wiring, how to flash
├── firmware/        # an Arduino sketch or an ESP-IDF project
├── hardware/        # KiCad schematic and PCB, bill of materials, wiring
└── docs/
```

`CMakeLists.txt` sits at the project level rather than in `firmware/`,
because an ESP-IDF project's own `CMakeLists.txt` occupies `firmware/`.
It contains one call:

```cmake
# Arduino: firmware/firmware.ino and firmware/sketch.yaml (default_fqbn).
arduino_sketch(NAME <project>
  DIR ${CMAKE_CURRENT_SOURCE_DIR}/firmware
  LIBS ${PROJECT_SOURCE_DIR}/libs/<lib>)

# ESP-IDF: firmware/ is a standard ESP-IDF project with sdkconfig.defaults.
esp_idf_project(NAME <project>
  DIR ${CMAKE_CURRENT_SOURCE_DIR}/firmware
  TARGET esp32s3)
```

`cmake/tests/arduino_cli` and `cmake/tests/esp_idf` are working examples.
