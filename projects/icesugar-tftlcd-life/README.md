# Conway's game of life on the POM-TFTLCD

The FPGA (field-programmable gate array) of an iCESugar v1.5 board runs
Conway's game of life on a torus of 120 × 160 cells, and shows it on the
POM-TFTLCD display. Each cell is a block of 2 × 2 pixels, white when it is
alive and dark blue when it is dead. The display shows one generation in
each frame, about 5 generations each second. A pseudo-random pattern starts
the game at power-on. Push S2 to start again with a new pattern.

The bounds are periodic: a glider that leaves the display at the right
edge comes back at the left edge, and the same is true for the top and the
bottom.

## The parts

- `libs/life`: the reference in C++, for any rule of the B/S family.
  Property tests check the laws of the torus for random rules: a shift of
  the grid, and the transpose of a square grid, commute with `step`.
- `gateware/life_step`: one generation from one grid memory into another,
  in about 2 clock cycles for each cell. `gateware/moore_step` does the
  scan, and `life_step` gives the rule. A property test compares it with
  `libs/life` on a 7 × 5 torus.
- `gateware/oscillator_seed`: the seed of each game. S2 resets the whole
  FPGA, so no register keeps a value from one game to the next. The seed
  mixes the counts of 12 MHz clock cycles in each of 64 periods of the
  internal 10 kHz oscillator (`SB_LFOSC`), which runs independently of the
  12 MHz clock.
- `gateware/life_seed`: the pseudo-random start pattern, from a 16-bit
  linear-feedback shift register (LFSR) that starts at the seed.
- `gateware/life_engine`: the four grid memories, the seed, the stepper and
  the change of the grids at each frame. Each grid has two copies, because
  the display and the stepper read it at the same time.
- `gateware/life_display`: all of the above, with `ili9341_display`
  (`ili9341` and `display_spi`), for any rule of the B/S family (`BIRTH`, `SURVIVE`). The
  top module of this project gives it the rule B3/S23.
  `icesugar-tftlcd-seeds` gives it B2/S, `icesugar-tftlcd-highlife` gives
  it B36/S23, `icesugar-tftlcd-daynight` gives it B3678/S34678,
  `icesugar-tftlcd-diamoeba` gives it B35678/S5678,
  `icesugar-tftlcd-morley` gives it B368/S245,
  `icesugar-tftlcd-2x2` gives it B36/S125, and
  `icesugar-tftlcd-replicator` gives it B1357/S1357.
- `gateware/life_view`: the colour of each pixel, from the cell under it.
  A test sends a frame through `ili9341_display` to a model
  display, and compares each pixel with the grid.

The design uses 1260 of the 5280 logic cells and 20 of the 30 EBR (block
RAM) blocks. One generation takes about 3.3 ms (about 39 000 clock cycles
for 19 200 cells, by calculation), much less than one frame.

## Connect, build and flash

Connect the display connector of the module (J2) to PMOD2, as for
`icesugar-tftlcd`. Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-life
cp build/projects/icesugar-tftlcd-life/icesugar-tftlcd-life/icesugar-tftlcd-life.bin /media/$USER/iCELink/
```

## Things to try

- Change `CELL` in `gateware/top.v` to 4 for a grid of 60 × 80 larger
  cells. A `CELL` of 1 needs 4 times the memory, more than the EBR blocks
  hold.
