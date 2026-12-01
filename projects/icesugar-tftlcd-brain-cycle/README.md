# Brian's Brain until it repeats

The same game as `icesugar-tftlcd-brain` (Brian's Brain on a torus of
60 × 80 cells), with a fast start. After the seed, the FPGA computes the
generations as fast as `brain_step` can, and the display shows the current
grid in each frame. A frame can then show parts of two generations. When
the state is periodic, the display shows the cycle, one generation in each
frame, again and again. Push S2 to start again with a new pattern.

## How the FPGA finds the cycle

`gateware/cycle_detector` does Brent's cycle search (`torus::find_cycle` in
`libs/torus` is the reference). It keeps one saved grid: the start grid,
then the generations 1, 3, 7, 15, ... It compares each cell of each new
generation with the saved cell while the stepper writes it, so the search
needs no time of its own. When a whole generation is equal to the saved
grid, the state is periodic, and the number of generations since the save
is the period.

A prototype ran Brian's Brain on a torus of 60 × 80 cells from 44 random
start patterns. Each run reached a periodic state: periods of 1 (all cells
off), 60, 80, 240 and 960 generations, found after at most 4335
generations. `moore_step` computes one generation of 60 × 80 cells in
about 10 000 clock cycles, 0.84 ms at 12 MHz (a calculation from its
row buffers), so a search of 4335 generations takes about 3.6 s.

## The parts

- `gateware/brain_engine` with `run_free`: the grids change roles as soon
  as each generation is complete (`grid_engine`).
- `gateware/cycle_detector`: Brent's search on the generation port of
  `brain_engine`, with the saved grid.
- `gateware/brain_cycle_engine`: the two above; `run_free` is high until
  `periodic`.

The design uses 1217 of the 5280 logic cells and 15 of the 30 EBR (block
RAM) blocks.

## Connect, build and flash

Connect the display connector of the module (J2) to PMOD2, as for
`icesugar-tftlcd`. Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-brain-cycle
cp build/projects/icesugar-tftlcd-brain-cycle/icesugar-tftlcd-brain-cycle/icesugar-tftlcd-brain-cycle.bin /media/$USER/iCELink/
```
