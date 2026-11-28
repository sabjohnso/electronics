# Breathing RGB LED on the iCESugar

The RGB LED (light-emitting diode) of an iCESugar v1.5 board "breathes".
Each colour becomes bright and then dark in approximately 2 s.  Then the
next colour starts, in the order of `icesugar-rgb-cycle`: off, red, green,
yellow, blue, magenta, cyan, white.

## What it teaches

- Pulse-width modulation (PWM): the FPGA (field-programmable gate array)
  cannot set a voltage between low and high, but it can turn the LED on and
  off fast.  `gateware/pwm` makes periods of 256 cycles of 12 MHz
  (approximately 47 000 periods each second).  The LED is on for `duty` of
  the 256 cycles, and the eye sees the average as the brightness.
- A triangle wave as a ramp: `gateware/triangle` counts the brightness up
  from 0 to 255 and back to 0, one step each 47 000 cycles.
- Composition: `gateware/top.v` connects three tested modules and has no
  logic of its own, apart from an AND gate and an inverter for each channel.

```
clk ─┬─ triangle ── brightness ── pwm ── on ──┐
     │                                        AND ── NOT ── LED pin
     └─ colour_step ── colour[n] ─────────────┘
```

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-rgb-breathe
cp build/projects/icesugar-rgb-breathe/icesugar-rgb-breathe/icesugar-rgb-breathe.bin /media/$USER/iCELink/
```

## Things to try

- The brightness seems to change fast near the dark end and slowly near the
  bright end, because the eye does not see brightness in proportion to the
  on time.  A table that converts the level to a duty (gamma correction)
  makes the change look even.
- Change `STEP_CYCLES` in `gateware/top.v` to make the breath faster or
  slower.  Keep `BREATH_CYCLES` as it is, so that the colour changes at the
  dark point.
