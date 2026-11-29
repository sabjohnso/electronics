# A CEK machine on the iCESugar

The FPGA (field-programmable gate array) evaluates terms of the untyped
lambda calculus with 16-bit integers. The computer sends a term over the
serial port, and the FPGA sends back the result. The machine is a CEK
(Control, Environment, Kontinuation) machine: its state is the term under
evaluation, the environment of its variables and the continuation, which
holds the remaining work.

## The parts

- `libs/cek`: the C++ model. `machine.hpp` is the specification of the
  gateware: the heap layout, the transitions and the count of steps.
  `reference.hpp` is a second evaluator that substitutes values; a property
  test compares the two. `image.hpp` gives the word format of a term,
  `text.hpp` the text syntax, and `wire.hpp` the serial protocol.
- `gateware/cek`: the machine in Verilog. A property test compares it with
  the C++ machine, for random terms and for random words.
- `gateware/image_loader`: receives a frame and writes the image memory.
- `gateware/outcome_text`: changes the outcome into a line of text.
- `gateware/top.v`: one SPRAM block holds the image (up to 8192 words), and
  two hold the heap (8192 cells of 4 words). The blue LED is on while the
  machine runs. After 10 000 000 steps, the machine stops with "error: out
  of fuel".
- The garbage collector copies the live cells from one half of the heap to
  the other half (Cheney's algorithm) when the current half is full. Each
  half has 4095 cells. Thus a loop that keeps few live cells, such as a
  countdown, can run for all of its fuel.
- `client/`: `cek-run` sends a term and prints the reply.

## Before you start

The serial port of the board connects to the FPGA only through the two
caps of J5. If the caps are on PMOD4 for the DIP switch, put them back on
J5.

## Build, flash and run

Run these commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-cek cek-run
cp build/projects/icesugar-cek/icesugar-cek/icesugar-cek.bin /media/$USER/iCELink/
build/projects/icesugar-cek/client/cek-run '(add 2 3)'
```

`cek-run` reads the term from standard input when it gets no term
argument, and `--port` selects a serial port other than `/dev/ttyACM0`.

## The text syntax

| Text          | Term                                   |
|---------------|----------------------------------------|
| `42`          | the integer 42 (0 to 65535)            |
| `#0`          | the variable of the nearest lambda     |
| `(lam B)`     | a lambda with the body `B`             |
| `(app F A)`   | `F` applied to `A`                     |
| `(add L R)`   | `L + R`, modulo 65536                  |
| `(sub L R)`   | `L - R`, modulo 65536                  |
| `(if0 C Z O)` | `Z` if `C` is 0, else `O`              |

A variable is a de Bruijn index: `#0` is the variable of the nearest
enclosing lambda, `#1` the one around it, and so on. Thus `(lam #0)` is the
identity function, and `(lam (lam #1))` gives its first argument.

The sum of 1 to 100, with the fixed-point combinator for call by value:

```sh
build/projects/icesugar-cek/client/cek-run '(app (app (lam (app (lam (app #1 (lam (app (app #1 #1) #0)))) (lam (app #1 (lam (app (app #1 #1) #0)))))) (lam (lam (if0 #0 0 (add #0 (app #1 (sub #0 1))))))) 100)'
```

The reply is `5050`.

A countdown from 10 000 is a loop with a tail call. Its live cells do not
increase, so the collector frees the rest of the heap again and again:

```sh
build/projects/icesugar-cek/client/cek-run '(app (app (lam (app (lam (app #1 (lam (app (app #1 #1) #0)))) (lam (app #1 (lam (app (app #1 #1) #0)))))) (lam (lam (if0 #0 0 (app #1 (sub #0 1)))))) 10000)'
```

The reply is `0`.

## The replies

| Reply                     | Meaning                                       |
|---------------------------|-----------------------------------------------|
| a number                  | the term gave this integer                    |
| `function`                | the term gave a lambda                        |
| `error: unbound variable` | an index is larger than the enclosing lambdas |
| `error: not a function`   | an application of an integer                  |
| `error: not an integer`   | `add`, `sub` or `if0` of a function           |
| `error: heap full`        | the live cells do not fit in a half (4095)    |
| `error: out of fuel`      | the term did not end in 10 000 000 steps      |
| `error: bad term`         | the image is not a term                       |
