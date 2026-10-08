# Hardware abstraction layer

Code that touches hardware depends only on the interfaces in this
directory, never on Arduino or ESP-IDF headers directly.

```
hal/
├── include/hal/   # interfaces: gpio, i2c, spi, clock, storage
├── arduino/       # implementation for Arduino
├── esp-idf/       # implementation for ESP-IDF
└── fake/          # test doubles for host tests
```

Host tests link against `fake/`; firmware links against the
implementation for its platform.  Interfaces are added when the first
project needs them.
