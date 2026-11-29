# Replicator on the POM-TFTLCD

The FPGA (field-programmable gate array) of an iCESugar v1.5 board runs
Replicator, a cellular automaton of the life family, on a torus of
120 × 160 cells, and shows it on the POM-TFTLCD display. The rule is
B1357/S1357: a cell is alive in the next generation when it has 1, 3, 5 or
7 live neighbours, whether it is alive or dead now. Each cell is a block of
2 × 2 pixels, white when it is alive and dark blue when it is dead. A
pseudo-random pattern starts the game at power-on. Push S2 to start again
with a new pattern.

The next state of a cell is the parity of its 8 neighbours. Thus the rule
is linear: the next generation of the exclusive or of two grids is the
exclusive or of their next generations. A property test in `libs/life`
checks this law for `life::replicator`.

The design is the same as `icesugar-tftlcd-life`, with another rule:
`gateware/life_display` takes the rule as two parameters, `BIRTH` and
`SURVIVE`. Bit n of each parameter is set when a count of n live
neighbours makes a dead cell alive, or keeps a live cell alive.

## Connect, build and flash

Connect the display connector of the module (J2) to PMOD2, as for
`icesugar-tftlcd`. Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-replicator
cp build/projects/icesugar-tftlcd-replicator/icesugar-tftlcd-replicator/icesugar-tftlcd-replicator.bin /media/$USER/iCELink/
```
