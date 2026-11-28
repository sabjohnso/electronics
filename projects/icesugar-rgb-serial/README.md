# Set the LED colour from the computer

The computer sets the colour of the RGB (red, green, blue) LED
(light-emitting diode) of an iCESugar v1.5 board over the serial port of
the on-board debugger.  The LED starts as off.

| Text      | Colour                                            |
|-----------|---------------------------------------------------|
| `k`       | off                                               |
| `r` `g` `b` | red, green, blue                                |
| `y` `c` `m` | yellow, cyan, magenta                           |
| `w`       | white                                             |
| `#rrggbb` | any colour: red, green and blue brightness in hex, for example `#ff8000` (orange) |

A character that is not a hex digit cancels an unfinished `#rrggbb`, and
then counts as a command of its own.  Other characters, for example a line
feed, change nothing.

## Send commands

The debugger shows its serial port as `/dev/ttyACM0`.  Your user must be in
the group `dialout`.  Set the port to 115200 baud with no conversion of
characters, then write text to it:

```sh
stty -F /dev/ttyACM0 115200 raw -echo
printf 'c' > /dev/ttyACM0          # cyan
printf '#ff8000' > /dev/ttyACM0    # orange
printf 'k' > /dev/ttyACM0          # off
```

A terminal program also works, for example
`picocom -b 115200 /dev/ttyACM0`.  Each key that you type is a command.

## What it teaches

- A UART (universal asynchronous receiver-transmitter) receiver:
  `gateware/uart_rx` finds the start bit, then samples each bit at its
  middle.  At 12 MHz and 115200 baud, a bit is 104 clock cycles.  Its
  property test sends random bytes with random gaps and with a bit time up
  to 3 % off.
- A small command parser: `gateware/colour_command` changes a stream of
  characters into a colour.  Its property tests check that `#` and six hex
  digits give exactly that colour, whatever came before.
- Three PWM (pulse-width modulation) channels: one `gateware/pwm` for each
  colour, into `SB_RGBA_DRV` as in `icesugar-rgb-hard-driver`.
- Clock domains: the serial line does not follow the 12 MHz clock.  Two
  flip-flops in `uart_rx` bring it into the clock domain before the logic
  uses it.

## Build and flash

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-rgb-serial
cp build/projects/icesugar-rgb-serial/icesugar-rgb-serial/icesugar-rgb-serial.bin /media/$USER/iCELink/
```

## Things to try

- Add a `uart_tx` module that sends the colour back as `#rrggbb` after
  each command.  The pin file names the transmit pin `uart_tx`.
- Send a slow fade from a shell loop:
  `for v in $(seq 0 8 255); do printf '#%02x0000' $v > /dev/ttyACM0; sleep 0.02; done`
