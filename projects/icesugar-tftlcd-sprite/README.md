# A bouncing square with changed-area updates

A white square of 32 × 32 pixels bounces over the colour bars of the
POM-TFTLCD display of an iCESugar v1.5 board.  It moves 2 pixels on each
axis every 10 ms, and it bounces off the edges of the display.

The design writes the full picture only once.  After that, each move writes
only the part of the display that changes: the bounding box of the old and
the new square.  Connect the display connector J2 of the module to PMOD2,
as for `icesugar-tftlcd` (see its README for the pin table).

## What it teaches

- Changed-area updates: `gateware/window_writer` sends an address window
  (commands `0x2a` and `0x2b`), the memory write command `0x2c` and the
  pixels of that window only.
- What to update: `gateware/sprite_mover` computes the bounding box of the
  old and the new square.  For a step of 2 pixels, the box is 34 × 34
  pixels.
- A pixel source for both writers: `gateware/sprite_overlay` gives the
  square colour inside the square and the colour of `colour_bars` outside
  it.  The full frame and each window use the same source, so the window
  also paints the background again where the square was.
- Two byte sources on one bus: `gateware/stream_switch` gives the bus to
  `ili9341` for the first frame, and then to `window_writer`.

The cost of each method (calculated):

| Method | Bytes for each step | Time for each step at 6 MHz |
|---|---|---|
| Full frame | 153 600 | about 230 ms |
| Bounding box of 34 × 34 pixels | 2 323 | about 3.5 ms |

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-sprite
cp build/projects/icesugar-tftlcd-sprite/icesugar-tftlcd-sprite/icesugar-tftlcd-sprite.bin /media/$USER/iCELink/
```

## Things to try

- Change `STEP` or `PERIOD_CYCLES` of `sprite_mover` in `gateware/top.v`.
  The update of a window takes about 3.5 ms, so a period below that makes
  the square wait for the bus.
- Change the colour of the square (`COLOUR` of `sprite_overlay`, in RGB
  5-6-5).
