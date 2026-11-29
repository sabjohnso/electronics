# 2x2 on the POM-TFTLCD

The FPGA (field-programmable gate array) of an iCESugar v1.5 board runs
2x2, a cellular automaton of the life family, on a torus of 120 × 160
cells, and shows it on the POM-TFTLCD display. The rule is B36/S125: a dead
cell with 3 or 6 live neighbours becomes alive, and a live cell with 1, 2
or 5 live neighbours stays alive. Each cell is a block of 2 × 2 pixels,
white when it is alive and dark blue when it is dead. A pseudo-random
pattern starts the game at power-on. Push S2 to start again with a new
pattern.

The design is the same as `icesugar-tftlcd-life`, with another rule:
`gateware/life_display` takes the rule as two parameters, `BIRTH` and
`SURVIVE`. Bit n of each parameter is set when a count of n live
neighbours makes a dead cell alive, or keeps a live cell alive.

## Connect, build and flash

Connect the display connector of the module (J2) to PMOD2, as for
`icesugar-tftlcd`. Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-2x2
cp build/projects/icesugar-tftlcd-2x2/icesugar-tftlcd-2x2/icesugar-tftlcd-2x2.bin /media/$USER/iCELink/
```
