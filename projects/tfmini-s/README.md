# TFMini-S with an ESP32

This example reads distance measurements from a Benewake TFMini-S LiDAR
(light detection and ranging) sensor over UART (universal asynchronous
receiver/transmitter) and logs them on the ESP32's USB (Universal Serial
Bus) console. It uses ESP-IDF (Espressif Internet of Things
Development Framework) v5.5.

At startup the firmware asks the sensor for its firmware version until the
sensor answers. While running, it reports when the sensor stops sending
data or sends data it cannot decode, and when the data returns. The board's
blue LED (light-emitting diode) shows the same states.

All protocol and application logic is plain C++20 with no hardware
dependencies, tested on the host with Catch2 and RapidCheck. The firmware
only connects that logic to the UART, the timer, the console, and the LED.

## Wiring

The TFMini-S needs a 5 V supply, and its UART signals are 3.3 V TTL
(transistor-transistor logic) levels, so it connects directly to the ESP32.
The pins below were tested on an ESP32 DevKit V1. In the table, GND is
ground, TX is transmit, RX is receive, and GPIO is a general-purpose
input/output pin.

| TFMini-S wire | Signal | ESP32 pin             |
|---------------|--------|-----------------------|
| Red           | +5 V   | 5V (VIN)              |
| Black         | GND    | GND                   |
| Green         | TX     | GPIO16 (UART2 RX)     |
| White         | RX     | GPIO17 (UART2 TX)     |

Check the wire colours against your cable's label; some cables differ. The
status LED is the board's built-in blue LED on GPIO2.

## Build, flash, and monitor

Run these from the repository root:

```sh
cmake --preset default                                # once
cmake -B build -Dtfmini-s_PORT=/dev/ttyUSB0           # once, to choose the port
cmake --build build --target tfmini-s                 # build
cmake --build build --target tfmini-s-flash           # build and flash
cmake --build build --target tfmini-s-monitor         # open the serial monitor
```

The flash target uses 115200 baud, set by `FLASH_BAUD` in this project's
`CMakeLists.txt`. On the board this example was tested with (a CP210x
USB-to-UART bridge), flashing at idf.py's default 460800 baud failed with
"No serial data received". To try another rate, set
`-Dtfmini-s_FLASH_BAUD=<baud>`.

To leave the monitor, press Ctrl+] (or Ctrl+T, then Ctrl+X). Ctrl+C does not
exit; the monitor sends it to the ESP32.

## What the firmware does

### Startup

1. The LED blinks once per second.
2. The firmware sends the "obtain firmware version" command and listens for
   the reply. If none arrives, it logs an error and asks again, listening
   twice as long each time: 100 ms, 200 ms, 400 ms, and so on, up to 5 s.
   It never gives up, so a sensor connected later is still found.
3. When the sensor answers, the firmware logs its version, the LED blinks
   three times quickly, and the firmware sets the sensor to 10 measurements
   per second. The change is not saved, so the sensor returns to its
   100 Hz factory default when it loses power.

### Running

Each measurement is logged, and the LED flashes for 20 ms. A healthy link
therefore makes the LED flicker 10 times per second; when no measurements
arrive, the LED stays off.

The firmware monitors the link with a 1 s timeout and logs each change
once:

| Condition                                        | Console line                                           |
|--------------------------------------------------|--------------------------------------------------------|
| No bytes for over 1 s (wiring or power)          | `E ... no data from sensor for over 1000 ms; ...`      |
| Bytes, but no valid frame for over 1 s (baud)    | `E ... bytes but no valid frame from sensor for ...`   |
| Measurements resume after either fault           | `I ... sensor data restored`                           |
| No reply to a version request at startup         | `E ... no reply to firmware version request (...)`     |

A reading whose strength is below 100 or equal to 65535 is logged as a
warning, `distance unreliable`, instead of a distance.

### Example output

Recorded from an ESP32-D0WD-V3 board with a TFMini-S attached:

```
I (293) tfmini: TFMini-S firmware 3.0.0
I (313) tfmini: distance 269 cm  strength 5150  chip 65.0 C
I (413) tfmini: distance 269 cm  strength 5154  chip 65.0 C
I (513) tfmini: distance 269 cm  strength 5161  chip 65.0 C
```

## Host tests

From the repository root:

```sh
cmake --build --preset default
ctest --preset host
```

The startup handshake and the read loop are tested against a scripted fake
sensor on a simulated clock, so retries, timeouts, and link faults are
checked without hardware.

## Layout

| Path                        | Contents                                                       |
|-----------------------------|----------------------------------------------------------------|
| `libs/tfmini/`              | Protocol: frames, decoders, commands, backoff, link monitor    |
| `libs/indicator/`           | LED patterns and the scheduler that decides what the LED shows |
| `libs/sensor_app/`          | Application flow: find the sensor, then read and supervise it  |
| `hal/esp-idf/sensor_uart/`  | The UART that connects the ESP32 to the sensor                 |
| `hal/esp-idf/status_led/`   | The board's blue LED                                           |
| `firmware/main/`            | Firmware: console output and the wiring of the parts above     |

The paths under `libs/` and `hal/` are relative to the repository root;
`firmware/main/` is relative to this directory.  Each library keeps its
tests in its own `test/` directory.  Its `CMakeLists.txt` builds it as an ESP-IDF
component when `ESP_PLATFORM` is defined, and as a plain CMake library with
its tests otherwise.

## Protocol summary

The sensor sends 9-byte measurement frames:

```
0x59 0x59 Dist_L Dist_H Strength_L Strength_H Temp_L Temp_H Checksum
```

- The checksum is the low byte of the sum of the first 8 bytes.
- Distance is unreliable when strength is below 100 or equal to 65535.
- Chip temperature in degrees Celsius is `raw / 8 - 256`.

Commands and their replies share one format,
`0x5A Length ID Payload... Checksum`, where Length counts every byte of the
frame and the checksum covers all bytes before it. Replies arrive mixed in
with measurement frames.

| Command                  | Bytes sent                | Reply                                          |
|--------------------------|---------------------------|------------------------------------------------|
| Obtain firmware version  | `5A 04 01 5F`             | `5A 07 01 V1 V2 V3 Checksum`, version V3.V2.V1 |
| Set frame rate           | `5A 06 03 LL HH Checksum` |                                                |
| Save settings            | `5A 04 11 6F`             |                                                |
| Restore factory settings | `5A 04 10 6E`             |                                                |
