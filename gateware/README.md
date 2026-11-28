# Gateware

Reusable Verilog modules for the iCE40 FPGA (field-programmable gate
array).  Each module has host tests.  Verilator converts the module into a
C++ model.  Catch2 and RapidCheck test the model, as they test the C++
libraries in `libs/`.

```
gateware/
├── <module>/
│   ├── CMakeLists.txt   # the Verilator model and its host tests
│   ├── src/<module>.v   # the module, for synthesis and for the tests
│   └── test/
│       ├── <module>_tb.v        # optional: sets parameters for the tests
│       └── test_<module>.cpp    # Catch2 and RapidCheck tests
└── boards/<board>/<board>.pcf   # the pins of a board
```

`CMakeLists.txt` follows this pattern:

```cmake
verilated_model(NAME <module>_model
  TOP <module>
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/<module>.v)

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
them.  Then `TOP` is `<module>_tb`, and `SOURCES` names both files.  The
test file states the same values.

A test includes `"V<top>.h"` and sets the inputs of the model.  After each
change, it calls `eval()`, for example once for each edge of the clock.
Verilator treats each lint warning as an error, so the Verilog must give
each operand the width of its context.

A project lists the `src/<module>.v` files that it uses in the `SOURCES` of
its `ice40_project()` call.  The top-level build adds every directory of
`gateware/` that has a `CMakeLists.txt`.
