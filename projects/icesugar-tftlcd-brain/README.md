# Brian's Brain on the POM-TFTLCD

The FPGA (field-programmable gate array) of an iCESugar v1.5 board runs
Brian's Brain on a torus of 60 × 80 cells, and shows it on the POM-TFTLCD
display. Each cell is a block of 4 × 4 pixels. A pseudo-random pattern of
on cells starts the game at power-on. Push S2 to start again with a new
pattern.

A cell has 3 states:

| State | Colour | Next state                                           |
|-------|--------|------------------------------------------------------|
| off   | black  | on if exactly 2 of its 8 neighbours are on, else off |
| on    | white  | dying                                                |
| dying | blue   | off                                                  |

A cell that turns on is dying in the next generation and off in the
generation after that. Thus a cell can be on in at most one of each three
consecutive generations.

## The parts

- `libs/brians_brain`: the reference in C++. Property tests check the
  laws: a shift and a transpose of the grid commute with `step`, each on
  cell becomes dying, each dying cell becomes off, and a grid with no on
  cells is all off after one generation.
- `gateware/brain_step`: one generation from one grid memory into
  another, with 2-bit cells. `gateware/moore_step` does the scan, as for
  `life_step` and `wireworld_step`. A property test compares it with
  `libs/brians_brain` on a 7 × 5 torus.
- `gateware/brain_engine`: `grid_engine` with `brain_step`, and
  `life_seed` as the loader: each live cell of the seed pattern is an on
  cell.
- `gateware/brain_view`: the colour of each pixel, from the cell under it.
- `gateware/oscillator_seed` and `gateware/ili9341_display`, as in the life
  projects.

The design uses 619 of the 5280 logic cells and 12 of the 30 EBR (block
RAM) blocks.

## Connect, build and flash

Connect the display connector of the module (J2) to PMOD2, as for
`icesugar-tftlcd`. Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-brain
cp build/projects/icesugar-tftlcd-brain/icesugar-tftlcd-brain/icesugar-tftlcd-brain.bin /media/$USER/iCELink/
```
