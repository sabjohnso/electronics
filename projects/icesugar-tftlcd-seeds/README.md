# Seeds on the POM-TFTLCD

The FPGA (field-programmable gate array) of an iCESugar v1.5 board runs
Seeds, a cellular automaton of the life family, on a torus of 120 × 160
cells, and shows it on the POM-TFTLCD display. The rule is B2/S: a dead
cell with exactly 2 live neighbours becomes alive, and each live cell dies
in the next generation. Each cell is a block of 2 × 2 pixels, white when it
is alive and dark blue when it is dead. A pseudo-random pattern starts the
game at power-on. Push S2 to start again with a new pattern.

The design is the same as `icesugar-tftlcd-life`, with another rule:
`gateware/life_display` takes the rule as two parameters, `BIRTH` and
`SURVIVE`. Bit n of each parameter is set when a count of n live
neighbours makes a dead cell alive, or keeps a live cell alive.

## Connect, build and flash

Connect the display connector of the module (J2) to PMOD2, as for
`icesugar-tftlcd`. Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-seeds
cp build/projects/icesugar-tftlcd-seeds/icesugar-tftlcd-seeds/icesugar-tftlcd-seeds.bin /media/$USER/iCELink/
```

## Things to try

- Other rules of the family in `gateware/top.v`, for example Life without
  Death (B3/S012345678: `BIRTH` 9'b000001000, `SURVIVE` 9'b111111111).
  `icesugar-tftlcd-highlife` shows HighLife (B36/S23),
  `icesugar-tftlcd-daynight` shows Day & Night (B3678/S34678),
  `icesugar-tftlcd-diamoeba` shows Diamoeba (B35678/S5678),
  `icesugar-tftlcd-morley` shows Morley (B368/S245),
  `icesugar-tftlcd-2x2` shows 2x2 (B36/S125), and
  `icesugar-tftlcd-replicator` shows Replicator (B1357/S1357).
