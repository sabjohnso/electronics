# RGB colour cycle on the iCESugar

The RGB LED (light-emitting diode) of an iCESugar v1.5 board shows its 8
on/off colours in turn, one colour each second:

| Step | Red | Green | Blue | Colour  |
|------|-----|-------|------|---------|
| 0    | off | off   | off  | off     |
| 1    | on  | off   | off  | red     |
| 2    | off | on    | off  | green   |
| 3    | on  | on    | off  | yellow  |
| 4    | off | off   | on   | blue    |
| 5    | on  | off   | on   | magenta |
| 6    | off | on    | on   | cyan    |
| 7    | on  | on    | on   | white   |

## What it teaches

- A counter that divides the 12 MHz clock: `gateware/colour_step` counts
  12 000 000 cycles, then adds 1 to a 3-bit colour.  Each bit of the colour
  is one channel of the LED.
- Active-low outputs: the LED has a common anode, so the FPGA
  (field-programmable gate array) turns a channel on with a low pin.
  `gateware/top.v` inverts each bit.
- Board pins by name: the port names of `top` (`led_red_n`, `led_green_n`,
  `led_blue_n`) are names in `gateware/boards/icesugar/icesugar.pcf`.

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-rgb-cycle
cp build/projects/icesugar-rgb-cycle/icesugar-rgb-cycle/icesugar-rgb-cycle.bin /media/$USER/iCELink/
```

The last command copies the bitstream to the USB (Universal Serial Bus)
drive of the board, which then programs the flash.  If the `udev` rule is
installed (see `docs/oss-cad-suite.md`),
`cmake --build build --target icesugar-rgb-cycle-flash` also works.

## Things to try

- Change `STEP_CYCLES` in `gateware/top.v` to `3_000_000` and flash again.
  The colours change four times each second.
- If a colour is wrong, for example red where the table gives green, the
  pin file has two channels in the wrong places.
