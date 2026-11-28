# Hardware scrolling on the POM-TFTLCD

Eight horizontal colour stripes move up the POM-TFTLCD display of an
iCESugar v1.5 board, one line each 10 ms.  The design writes the picture
only once.  After that, the scroll hardware of the ILI9341 display
controller moves the picture, and each step is a command of only 3 bytes.

Connect the display connector J2 of the module to PMOD2, as for
`icesugar-tftlcd` (see its README for the pin table).

## What it teaches

- Scroll hardware: the command `0x33` (vertical scrolling definition) sets
  a scroll area of all 320 lines.  The command `0x37` (vertical scrolling
  start address) sets the line of the display memory that shows at the top
  of the scroll area.  The display memory does not change.
- Two byte sources on one bus: `gateware/ili9341` sends the setup and one
  frame.  At its `frame_done`, `gateware/ili9341_scroll` becomes `active`,
  and the top module gives it the bus.
- The cost of each method:

  | Method | Bytes for each step |
  |---|---|
  | Full frame (`icesugar-tftlcd-scroll`) | 153 600 |
  | Scroll command (this project) | 3 |

- A limit of the hardware: the controller scrolls only along its 320 lines,
  so the stripes move up, not to the side.  To see them move to the side,
  hold the display on its side.

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-hwscroll
cp build/projects/icesugar-tftlcd-hwscroll/icesugar-tftlcd-hwscroll/icesugar-tftlcd-hwscroll.bin /media/$USER/iCELink/
```

## Things to try

- Change `PERIOD_CYCLES` of `ili9341_scroll` in `gateware/top.v`.  At
  12 000 (1 ms), the stripes go once round in 0.32 s.
- Make a fixed area: a top area that is not 0 in the `0x33` command keeps
  those lines still, for example for a title, while the rest scrolls.
