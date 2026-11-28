# Breathing RGB LED through the hard LED driver

This project does the same as `icesugar-rgb-breathe`: each colour of the RGB
(red, green, blue) LED (light-emitting diode) becomes bright and then dark
in approximately 2 s, and then the next colour starts.  The difference is
the output stage.  This project uses `SB_RGBA_DRV`, the constant-current
LED driver in the iCE40UP5K, in place of plain output pins.

## What it teaches

- A vendor primitive: `SB_RGBA_DRV` is a hard block of the FPGA
  (field-programmable gate array), not logic that yosys makes from
  Verilog.  `gateware/top.v` instantiates it by name, and yosys and
  nextpnr place the one driver that the chip has.  The build log of
  nextpnr shows `SB_RGBA_DRV: 1/ 1 100%`.
- Constant current: when its PWM (pulse-width modulation) input is high,
  the driver sinks a set current at its output pin.  The design sets half
  current mode (`CURRENT_MODE "0b1"`) and `"0b000001"` for each channel,
  which is 2 mA.  The iCE40 LED Driver Usage Guide gives these values,
  from 2 mA to 12 mA in half current mode and from 4 mA to 24 mA in full
  current mode.
- Active-high control: the driver turns the LED on when its PWM input is
  high, so the design needs no inverter.
- Fixed pins: the outputs RGB0, RGB1 and RGB2 of the driver can go only to
  pins 39, 40 and 41.  On the iCESugar these are blue, red and green.

## Host tests

The yosys simulation model of `SB_RGBA_DRV` is a black box with no
behaviour, so this project has no host test.  The modules that drive the
driver (`triangle`, `pwm` and `colour_step`) have their own tests.

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-rgb-hard-driver
cp build/projects/icesugar-rgb-hard-driver/icesugar-rgb-hard-driver/icesugar-rgb-hard-driver.bin /media/$USER/iCELink/
```

## Things to try

- Change `RGB1_CURRENT` (red) to `"0b000011"` (4 mA in half current mode).
  Red becomes brighter than the other colours.  Each colour of the LED has
  a different efficiency, so different currents can make the colours look
  equally bright.
- The iCE40UP5K also has `SB_LEDDA_IP`, a hard PWM controller that can
  make the breath with no logic of your own.  nextpnr shows
  `SB_LEDDA_IP: 0/ 1` because this design does not use it.
