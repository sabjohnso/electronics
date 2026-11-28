# Colour bars on the POM-TFTLCD

An iCESugar v1.5 board makes the POM-TFTLCD display module show eight
vertical colour bars: white, yellow, cyan, green, magenta, red, blue and black,
from the left.

## Hardware

The schematic of the module (`schematic/pmod-tftlcd-v1.1.pdf` in
<https://github.com/wuxx/icesugar>) does not name the display controller.
The design assumes an ILI9341 with 240 × 320 pixels.  The vendor repository
includes the ILI9341 data sheet.  The vendor listing states a 2.8 inch
display with 320 × 240 pixels.  If the bars show on the display, the
assumption is correct.

The module has two PMOD (peripheral module) connectors.  J2 connects the
display, and J3 connects the touch controller, which this project does not
use.  Connect J2 to PMOD2 of the iCESugar.  The table also gives the pin of
the FPGA (field-programmable gate array) for each signal:

| J2 pin | Signal | iCESugar pin | FPGA pin |
|--------|--------|--------------|----------|
| 1      | CS     | PMOD2 pin 12 | 45       |
| 2      | MOSI   | PMOD2 pin 11 | 43       |
| 4      | SCK    | PMOD2 pin 9  | 36       |
| 10     | D/C    | PMOD2 pin 3  | 42       |

The module numbers J2 in mirror image to the PMOD connector of the board:
pin n of J2 is pin 13 − n of PMOD2.  The power pins (5 and 8 ground, 6
and 7 3.3 V) are the same in both numbers, so a wrong guess still lights
the backlight but leaves the display white.  A simulation of the vendor
demo `demo/MuraxSoC_pmod_tftlcd.bin` confirmed the pins: SCK changes on
PMOD2 pin 9, MOSI on pin 11, CS on pin 12 and D/C on pin 3.

CS (chip select) stays low.  The SPI (Serial Peripheral Interface) clock is
6 MHz.  The module has no connection for the data output of the display,
so the FPGA cannot read the display.

Do not use PMOD1.  Its pins 2 and 11 also connect to the serial port of the
on-board debugger.

## Design

`gateware/top.v` connects three modules of `gateware/`:

- `colour_bars` gives the colour of each column.
- `ili9341` makes the byte stream: a wait of 150 ms, the software reset, a
  wait, the sleep out command, a wait, the setup commands, and then two
  bytes for each pixel.  It sends one frame, and the display keeps it.
- `spi_tx` sends each byte on the SPI bus.

## Build and flash

Install the OSS CAD Suite and the `udev` rule first (see
`docs/oss-cad-suite.md`).  Then run these commands from the repository
root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd         # make the bitstream
cmake --build build --target icesugar-tftlcd-flash   # write it to the board
```

## If the colours are wrong

The design sends the memory access control command (`0x36`) with the value
`0x48`.  The columns go from right to left (MX), and the colour order is
blue-green-red (BGR).  If red and blue change places, the panel uses the
other colour order.  Change the value to `0x40` in
`gateware/ili9341/src/ili9341.v` and in
`gateware/ili9341/test/test_ili9341.cpp`.  If the bars show in the opposite
order, change bit 6 (MX).
