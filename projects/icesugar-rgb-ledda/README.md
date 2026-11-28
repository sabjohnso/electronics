# Fade in hardware with the LEDDA controller

The RGB (red, green, blue) LED (light-emitting diode) of an iCESugar v1.5
board fades in and out in cyan.  `SB_LEDDA_IP`, the hard PWM (pulse-width
modulation) controller of the iCE40UP5K, makes the fade.  The logic of the
design only writes 9 registers of the controller once, after the FPGA
(field-programmable gate array) starts.

Compare it with `icesugar-rgb-hard-driver`, which makes the fade with the
`triangle` and `pwm` modules: that design uses 131 logic cells, and this
design uses 24.

## What it teaches

- A register bus: hard blocks often have registers, and the logic must
  write them.  `gateware/bus_writer` writes a table of (address, value)
  entries on the LED control bus: one rising clock edge with `LEDDCS` and
  `LEDDDEN` high for each entry.  Then its `done` output starts the
  controller through `LEDDEXE`.
- Two hard blocks together: `SB_LEDDA_IP` makes the PWM signals, and
  `SB_RGBA_DRV` drives the LED with a constant current.
- A port that the chip does not have: the guide lists `LEDDRST`, but
  nextpnr finds no wire for it on the iCE40UP5K
  (`ERROR: No wire found for port LEDDRST`).  `gateware/top.v` leaves it
  unconnected.

## The register table

The iCE40 LED Driver Usage Guide (Appendix D) gives the addresses and the
fields.

| Address | Register | Value | Meaning |
|---------|----------|-------|---------|
| `1000`  | LEDDCR0  | `0xc0` | Controller on, 250 Hz PWM |
| `1001`  | LEDDBR   | 187    | Prescale: 12 MHz / 64 kHz - 1 |
| `1010`  | LEDDONR  | 32     | On time 32 × 0.032 s = 1.024 s |
| `1011`  | LEDDOFR  | 32     | Off time 1.024 s |
| `0101`  | LEDDBCRR | `0xc7` | Fade on, the same fade for off, ramp 1.024 s |
| `0110`  | LEDDBCFR | `0x00` | Not used (LEDDBCRR bit 6 sets the off ramp) |
| `0001`  | LEDDPWRR | `0x00` | Red brightness |
| `0010`  | LEDDPWRG | `0xff` | Green brightness |
| `0011`  | LEDDPWRB | `0xff` | Blue brightness |

## Host tests

`gateware/bus_writer` has property tests: for a random table, the bus
carries each entry once and in order, and nothing after `done`.  The yosys
models of `SB_LEDDA_IP` and `SB_RGBA_DRV` are black boxes, so the fade
itself has no host test.

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-rgb-ledda
cp build/projects/icesugar-rgb-ledda/icesugar-rgb-ledda/icesugar-rgb-ledda.bin /media/$USER/iCELink/
```

## Things to try

- Change the three brightness values (entries 6, 7 and 8 in
  `gateware/top.v`) to make another colour.
- Change the rate in LEDDBCRR (the low 4 bits) from `0111` to `0011`
  (0.512 s) for a faster ramp.
- Set LEDDBCRR bit 5 to 1: the controller then sets the ramp rate from the
  brightness of each colour.
