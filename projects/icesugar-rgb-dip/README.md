# RGB colours from the DIP switch on the iCESugar

Switches 1, 2 and 3 of the DIP (dual in-line package) switch S1 of an
iCESugar v1.5 board turn the red, green and blue channels of the RGB LED
(light-emitting diode) on and off:

| Switch | LED channel | PMOD4 cap |
|--------|-------------|-----------|
| 1      | red         | p18-s1    |
| 2      | green       | p19-s2    |
| 3      | blue        | p20-s3    |

The switches connect to the FPGA (field-programmable gate array) only
through jumper caps (2.54 mm) across PMOD4, with the labels in the table.
The board comes with no caps on PMOD4. You can use the two caps of J5,
but J5 then does not connect the serial port to the FPGA. Put the caps
back on J5 before you use a project with the serial port.

## What it teaches

- The `SB_IO` cell: `gateware/top.v` sets each switch pin as an input with
  the internal pull-up resistor of the iCE40. A pin with no cap then reads
  high, and its LED channel stays off.
- Active-low signals end to end: a switch in the ON position gives a low
  level, and a low output turns an LED channel on. Thus the design needs no
  inverter and no clock.
- Mixed colours: switches 1 and 2 ON give yellow, 1 and 3 magenta, 2 and 3
  cyan, and all three white.

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-rgb-dip
cp build/projects/icesugar-rgb-dip/icesugar-rgb-dip/icesugar-rgb-dip.bin /media/$USER/iCELink/
```

## Things to try

- Remove the cap of a switch. Its channel stays off in both positions,
  because the pull-up resistor holds the pin high.
- Change `PULLUP` to `1'b0` for a switch, remove its cap and flash again.
  The pin then floats, and the channel can turn on and off when you touch
  the header.
