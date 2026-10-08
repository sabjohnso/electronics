# Electronics

Firmware, hardware designs and shared libraries for several electronics
projects.  CMake drives every build: host unit tests, Arduino sketches
(through `arduino-cli`) and ESP-IDF projects (through `idf.py`).

## Layout

| Directory   | Contents                                                           |
|-------------|--------------------------------------------------------------------|
| `cmake/`    | CMake modules that build, flash and monitor firmware, and their tests |
| `libs/`     | Portable libraries with no hardware dependencies, tested on the host |
| `hal/`      | Hardware abstraction layer: interfaces and one implementation per platform |
| `projects/` | One directory per project: firmware, hardware and documentation    |
| `tools/`    | Pinned tool versions and helper scripts                            |
| `docs/`     | Conventions that apply to the whole repository                     |

## Prerequisites

- CMake 3.25 or later and Ninja.
- `arduino-cli`, with the cores the sketches use installed.  Without it,
  Arduino sketches are skipped with a warning.
- ESP-IDF at the version in `tools/idf-version`, installed with its
  `install.sh`.  CMake looks for it in `$IDF_PATH`, then `~/esp/esp-idf`;
  set `-DESP_IDF_PATH=<dir>` to override.  There is no need to source
  `export.sh`.  Without ESP-IDF, ESP-IDF projects are skipped with a warning.

## Usage

```sh
cmake --preset default            # configure into build/
cmake --build --preset default    # build host tests and all firmware
ctest --preset host               # tests that need no firmware toolchain
ctest --preset all                # all tests, including firmware builds

cmake --build build --target <project>          # build one firmware
cmake --build build --target <project>-flash    # build and flash it
cmake --build build --target <project>-monitor  # open its serial monitor
cmake -B build -D<project>_PORT=/dev/ttyUSB0    # choose the serial port
```
