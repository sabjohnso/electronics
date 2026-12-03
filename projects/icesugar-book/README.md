# An order book on the iCESugar

The FPGA (field-programmable gate array) of an iCESugar v1.5 board keeps
the order book of one instrument from a stream of NASDAQ TotalView-ITCH 5.0
messages. It sends an output each time that the top of the book changes:
the best bid price and size, or the best ask price and size. A change below
the best bid or above the best ask gives no output.

## The stream

The computer sends the messages over the serial port of the iCELink
(`/dev/ttyACM0`, 115200 baud, 8N1), each with a 2-byte big-endian length in
front of it. The book takes the System Events, and the order messages of
the stock locate 1:

| Message                   | Type | Effect on the book                          |
|---------------------------|------|---------------------------------------------|
| System Event, code O      | S    | makes a new, empty book (any stock locate)  |
| Add Order                 | A, F | adds an order                               |
| Order Executed            | E, C | takes shares from an order                  |
| Order Cancel              | X    | takes shares from an order                  |
| Order Delete              | D    | removes an order                            |
| Order Replace             | U    | replaces an order with a new one, same side |

Other types, other lengths, other event codes and other stock locates
have no effect.

## The outputs

- A top of book: `T`, then the bid price, the bid size, the ask price and
  the ask size, each 4 bytes big-endian. An empty side has 0 and 0.
- An error: `R`, then the code (1 price out of range, 2 book full, 3
  unknown order, 4 duplicate order) and the 8-byte reference.

`libs/book` is the reference: `book::Book` gives the same outputs for the
same stream, and `book::encode` gives their bytes.

## Limits

- At most 3072 live orders, in a hash table of 4096 slots in two SPRAM
  (single-port RAM) blocks.
- Two ladders of 8192 prices, $0.01 apart, in the other two SPRAM blocks.
  The first price of the stream sets the ladders: 4096 ticks below it to
  4095 ticks above it.
- The serial port carries about 300 Add Order messages each second (a
  calculation). The FPGA keeps up with the stream as long as its outputs
  fit on the serial port back. A 512-byte FIFO takes short bursts; the red
  LED shows an overflow of this FIFO.
- The start of messages (System Event, code O) clears both memories in
  about 1.4 ms (16 384 clock cycles at 12 MHz, a calculation). S2 or a new
  copy of the bitstream also starts a new, empty book.

## Build, flash and test

The serial port needs the caps on J5 (pins 1-4 and 2-3). Run these
commands from the repository root:

```sh
cmake --preset default
cmake --build build --target icesugar-book book-run
cp build/projects/icesugar-book/icesugar-book/icesugar-book.bin /media/$USER/iCELink/
build/projects/icesugar-book/client/book-run /dev/ttyACM0 2000 1
```

`book-run [port] [messages] [seed]` sends the start of messages, then a
random stream, one message at a time, and checks each answer with
`libs/book`. Thus each run starts with an empty book. A run of 20 000 messages
(seed 3) gave 6861 outputs, all as `libs/book`, in 68 s.

## The parts

- `libs/itch`: the messages, the parser, the serializer and the frames.
- `libs/book`: the reference book, and the bytes of the outputs.
- `gateware/byte_fifo`, `gateware/message_framer`, `gateware/itch_parser`:
  the bytes, the messages, and one command for each message.
- `gateware/order_table`: the hash table of the live orders (linear
  probing, backward-shift deletion).
- `gateware/price_ladder`: the ladders and the best levels; it searches
  the ladder when a best level becomes empty.
- `gateware/book_engine`: the commands on the table and the ladders, in
  the order of `book::Book`; it clears both memories after power-on.
- `gateware/output_encoder`: the bytes of the outputs.
- `gateware/book_pipeline`: all of the above between `uart_rx` and
  `uart_tx`.

The design uses 3475 of the 5280 logic cells, 1 of the 30 EBR blocks and
all 4 SPRAM blocks.
