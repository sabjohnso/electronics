# Wireworld on the POM-TFTLCD

The FPGA (field-programmable gate array) of an iCESugar v1.5 board runs
Wireworld on a torus of 60 × 80 cells, and shows it on the POM-TFTLCD
display. Each cell is a block of 4 × 4 pixels. Push S2 to start the circuit
again.

A Wireworld cell has 4 states:

| State         | Colour | Next state                                          |
|---------------|--------|-----------------------------------------------------|
| empty         | black  | empty                                               |
| electron head | blue   | electron tail                                       |
| electron tail | red    | conductor                                           |
| conductor     | yellow | electron head if 1 or 2 of its 8 neighbours are heads, else conductor |

Thus an electron (a head and the tail behind it) moves one cell along a
conductor in each generation.

## The start circuit

`circuit.txt` holds the start circuit, one character for each cell: `.`
empty, `H` electron head, `t` electron tail, `#` conductor. From the top:

- A clock: a loop of 12 cells with one electron sends an electron each 12
  generations. The wire forks to two diodes. The upper diode lets the
  electrons through; the lower diode, in the other direction, stops them.
- An OR gate. A clock of 12 cells feeds its upper input, and a clock of 18
  cells feeds its lower input. The output has an electron for each input
  electron, and one electron when the two inputs get an electron at the
  same time.
- An exclusive-or gate, with the same two clocks. The output has an
  electron only when one input gets an electron alone.

From generation 42, the circuit repeats each 36 generations.
`test/test_circuit.cpp` checks these facts with `libs/wireworld`.

## The parts

- `libs/wireworld`: the reference in C++, with the text form and
  `verilog_rom`. Property tests check the laws: a shift and a transpose of
  the grid commute with `step`, `step` keeps the empty cells, and a grid
  with no electrons does not change.
- `tools/wireworld_rom.cpp`: `wireworld-rom` writes `circuit.txt` as the
  Verilog read-only memory `start_circuit` at each build.
- `gateware/wireworld_step`: one generation from one grid memory into
  another, with 2-bit cells. `gateware/moore_step` does the scan, as for
  `life_step`. A property test compares it with
  `libs/wireworld` on a 7 × 5 torus.
- `gateware/rom_loader`: copies the start circuit into the current grid.
- `gateware/grid_engine`: the four grid memories and the change of the
  grids at each frame, the same as for the game of life.
- `gateware/wireworld_engine`: `rom_loader`, `wireworld_step` and
  `grid_engine`.
- `gateware/wireworld_view`: the colour of each pixel, from the cell under
  it.
- `gateware/ili9341_display`: `ili9341` and `display_spi`, as for the
  game of life.

The design uses 545 of the 5280 logic cells and 15 of the 30 EBR (block
RAM) blocks.

## Connect, build and flash

Connect the display connector of the module (J2) to PMOD2, as for
`icesugar-tftlcd`. Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-tftlcd-wireworld
cp build/projects/icesugar-tftlcd-wireworld/icesugar-tftlcd-wireworld/icesugar-tftlcd-wireworld.bin /media/$USER/iCELink/
```

## Things to try

- Draw another circuit in `circuit.txt`. The build writes the new start
  circuit into the bitstream. Keep the size of 60 × 80 cells, or change
  `test/test_circuit.cpp` too.
