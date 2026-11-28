# Moving colour bars on the POM-TFTLCD

The eight colour bars of `icesugar-tftlcd` move across the POM-TFTLCD
display of an iCESugar v1.5 board, 8 pixels after each frame.  Connect the
display connector J2 of the module to PMOD2, as for `icesugar-tftlcd` (see
its README for the pin table).

## What it teaches

- A frame loop: with `REPEAT = 1`, `gateware/ili9341` sends the address
  window, the memory write command and a full frame again and again.  It
  uses `gateware/window_writer` for each frame.  Its `frame_done` output is
  high for one clock cycle after the last pixel of each frame.
- A change between frames: `gateware/scroller` adds 8 to an offset at each
  `frame_done`, and gives `colour_bars` the column (x + offset) mod 240.
  The offset never changes in the middle of a frame, so a frame never shows
  two positions of the pattern.
- The speed of the bus: one frame is 240 × 320 pixels × 2 bytes = 153 600
  bytes.  `spi_tx` sends one byte in 17 or 18 cycles of 12 MHz (16 cycles
  for the 8 bits at 6 MHz, and the handshake).  Thus a frame takes about
  0.22 s, and the bars move about 4 times each second.

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-scroll
cp build/projects/icesugar-tftlcd-scroll/icesugar-tftlcd-scroll/icesugar-tftlcd-scroll.bin /media/$USER/iCELink/
```

## Things to try

- Change `STEP` of `scroller` in `gateware/top.v`: a larger step moves the
  bars faster, but in bigger jumps.
- A faster frame needs a faster SPI clock.  The ILI9341 accepts a serial
  clock of up to 10 MHz.  The PLL of the iCE40 (`SB_PLL40_PAD`) can make a
  faster system clock from the 12 MHz oscillator.
- Update only a part of the display: a smaller address window (commands
  `0x2a` and `0x2b`) makes each frame shorter.
