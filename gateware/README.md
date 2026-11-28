# Gateware

Reusable Verilog modules for the iCE40 FPGA (field-programmable gate
array).  Each module has host tests.  Verilator converts the module into a
C++ model.  Catch2 and RapidCheck test the model, as they test the C++
libraries in `libs/`.

```
gateware/
├── <module>/
│   ├── module.cmake     # the source list of the module
│   ├── CMakeLists.txt   # the Verilator model and its host tests
│   ├── src/<module>.v   # the module, for synthesis and for the tests
│   └── test/
│       ├── <module>_tb.v        # optional: sets parameters for the tests
│       └── test_<module>.cpp    # Catch2 and RapidCheck tests
└── boards/<board>/<board>.pcf   # the pins of a board
```

## The source list: module.cmake

`module.cmake` declares the Verilog files of the module and the other
modules that it uses (`cmake/Gateware.cmake`):

```cmake
gateware_module(NAME <module>
  SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/<module>.v
  DEPENDS <other-module>)
```

The top-level build reads all `module.cmake` files before it adds any
directory, so the order of the directories does not matter.  A design names
the modules that it uses in `MODULES`, and gets the files of their
dependencies too.  For example, a design that names `ili9341` also gets
`window_writer.v`.  When a module starts to use another module, only its
`module.cmake` changes.

## The tests: CMakeLists.txt

`CMakeLists.txt` follows this pattern:

```cmake
verilated_model(NAME <module>_model
  TOP <module>
  MODULES <module>)

if(TARGET <module>_model)
  add_host_test(NAME <module>_tests
    SOURCES test/test_<module>.cpp
    LIBS <module>_model)
endif()
```

Without the OSS CAD Suite (see `docs/oss-cad-suite.md`),
`verilated_model()` defines no target, and the `if` skips the tests.

When a test needs parameters that are not the defaults, for example a short
wait or a small display, a test bench module in `test/<module>_tb.v` sets
them.  Then `TOP` is `<module>_tb`, and `SOURCES` names the test bench in
addition to `MODULES <module>`.  The test file states the same values.

A test includes `"V<top>.h"` and sets the inputs of the model.  After each
change, it calls `eval()`, for example once for each edge of the clock.
Verilator treats each lint warning as an error, so the Verilog must give
each operand the width of its context.

## Projects

A project names the modules that it uses in the `MODULES` of its
`ice40_project()` call, and its own `gateware/top.v` in `SOURCES`.  The
top-level build adds every directory of `gateware/` that has a
`CMakeLists.txt`.
