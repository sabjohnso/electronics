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

`esp-idf/` also holds ESP-IDF components that several projects share,
one directory per component, each passed to `esp_idf_project()` in
`COMPONENTS`:

| Component     | Contents                                                |
|---------------|---------------------------------------------------------|
| `sensor_uart` | UART2 link to a TFMini-S (GPIO17 TX, GPIO16 RX)         |
| `status_led`  | the DevKit V1 blue LED on GPIO2, playing `indicator` patterns |
