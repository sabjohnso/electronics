# RGB colour step with a switch on the iCESugar

The RGB LED (light-emitting diode) of an iCESugar v1.5 board goes to its
next on/off colour each time switch 1 of the DIP (dual in-line package)
switch S1 changes position. The colours come in the same order as in
`icesugar-rgb-cycle`: off, red, green, yellow, blue, magenta, cyan, white,
then off again.

The push button S2 of the board is not an input of the design. S2 connects
the CRESET_B pin of the FPGA (field-programmable gate array) to ground. When
you push it, the FPGA loads the bitstream from the flash again.

The design starts with the LED off and expects switch 1 in the OFF
position (high level). If switch 1 is ON at the start, the debouncer sees
one change after 10 ms, and the LED starts red.

## What it teaches

- Contact bounce: a mechanical switch opens and closes some times before it
  stays in its new position. `gateware/debouncer` changes its output only
  after the input keeps a level for 10 ms (120 000 cycles of 12 MHz).
- Synchronization: the switch is not synchronous to the clock.
  `gateware/debouncer` puts the input through two flip-flops before it uses
  it, which decreases the risk of metastability.
- Edges from levels: `gateware/change_pulse` makes a pulse of one cycle at
  each change of the debounced level, and `gateware/colour_counter` adds 1
  to the colour at each pulse.

## Build and flash

The switches connect to the FPGA only through jumper caps (2.54 mm) on
PMOD4. Switch 1 needs a cap across the pins with the labels p18 and s1
(PMOD4 pins 10 and 3). The board comes with no caps on PMOD4. You can use
a cap from J5, but J5 then does not connect the serial port to the FPGA.
Put the cap back on J5 before you use a project with the serial port, for
example `icesugar-rgb-serial`. Tested on the board with a cap from J5.

Remove the tape from the DIP switch if it has tape. Run these commands
from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-rgb-switch-step
cp build/projects/icesugar-rgb-switch-step/icesugar-rgb-switch-step/icesugar-rgb-switch-step.bin /media/$USER/iCELink/
```

## Things to try

- Change `STABLE_CYCLES` in `gateware/top.v` to `1` and flash again. Each
  bounce of the switch then counts as a change, so the colour sometimes
  moves more than one step.
- The switches share pins with PMOD4. Do not connect a PMOD module to PMOD4
  while a switch is ON, because the switch connects that pin to ground.
