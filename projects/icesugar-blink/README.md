# Blink on the iCESugar

The green LED (light-emitting diode) of an iCESugar v1.5 board blinks once
each second.  This project tests the full chain from the Verilog source to
the board: synthesis, place and route, the bitstream and the programmer.

The design is `gateware/top.v`.  It uses `gateware/blinker` of the
repository with a half period of 6 000 000 cycles of the 12 MHz clock.

## Build and flash

Install the OSS CAD Suite and the `udev` rule first (see
`docs/oss-cad-suite.md`).  Then run these commands from the repository
root:

```sh
cmake --preset default
cmake --build build --target icesugar-blink         # make the bitstream
cmake --build build --target icesugar-blink-flash   # write it to the board
```

The bitstream is
`build/projects/icesugar-blink/icesugar-blink/icesugar-blink.bin`.  You can
also copy this file to the USB (Universal Serial Bus) drive that appears
when you connect the board.
