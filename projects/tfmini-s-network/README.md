# TFMini-S over Wi-Fi

An ESP32 reads a Benewake TFMini-S distance sensor and serves its
measurements on the local network. A client opens a session over TCP
(Transmission Control Protocol); the server then sends each measurement to
the client over UDP (User Datagram Protocol), stamped with the server's
time. Both sides send heartbeats over the session, and each side closes a
session whose peer stays silent for longer than the timeout. Either side
can end a session with a `BYE` message.

The client, `tfmini-client`, runs on Linux and prints each measurement in
the text format of the [tfmini-s](../tfmini-s/README.md) console.

The protocol has no authentication. Use it only on a trusted network.

## Wiring

The same as [tfmini-s](../tfmini-s/README.md#wiring): sensor TX to GPIO16,
sensor RX to GPIO17, 5 V and ground. The board's blue LED shows the same
states as in tfmini-s.

## Wi-Fi settings

The firmware takes the Wi-Fi network name and password from the cache
variables `WIFI_SSID` and `WIFI_PASSWORD`, which every project in the
repository shares; see [Wi-Fi credentials](../../README.md#wi-fi-credentials).
Without `WIFI_SSID`, the top-level build skips this firmware with a
warning. Changing either value rebuilds the firmware.

Other settings, with their defaults, are in `firmware/main/Kconfig.projbuild`:
the host name (`tfmini`), the TCP port (5000), the maximum number of
clients (4), the NTP (Network Time Protocol) server (`pool.ntp.org`) and the
sensor's frame rate (10 Hz).

## Build, flash, and run

From the repository root:

```sh
cmake --preset mine                                          # once; see Wi-Fi settings
cmake -B build -Dtfmini-s-network_PORT=/dev/ttyUSB0          # once, to choose the port
cmake --build build --target tfmini-s-network-flash          # build and flash
cmake --build build --target tfmini-s-network-monitor        # optional: the ESP32's console
build/projects/tfmini-s-network/client/tfmini-client tfmini.local [port]
```

The ESP32 answers mDNS (multicast DNS) queries for `tfmini.local` and
advertises the service `_tfmini._tcp` (`avahi-browse -r _tfmini._tcp` lists
it). On Linux, resolving `.local` names needs Avahi and `mdns4_minimal` in
the `hosts` line of `/etc/nsswitch.conf`; without them, give the client the
address that the ESP32's console prints.
Interrupt the client with Ctrl+C; it says `BYE` before it exits.

Client output recorded from an ESP32-D0WD-V3 with a TFMini-S attached:

```
I 2026-10-08T23:43:48.363Z  joined session 1727590782; TFMini-S firmware 3.0.0
2026-10-08T23:43:48.370Z  seq 325  distance 20 cm  strength 17911  chip 42.0 C
2026-10-08T23:43:48.469Z  seq 326  distance 20 cm  strength 17886  chip 42.0 C
2026-10-08T23:43:48.568Z  seq 327  distance 20 cm  strength 17738  chip 42.0 C
```

A sample line shows the server's UTC (Coordinated Universal Time) time, or
`boot+<seconds>` until the server has set its clock by NTP. Other lines
start with `I` (information), `W` (warning, such as missed samples) or `E`
(error), then the client's own time.

## Protocol

Integers are little-endian. Each TCP message is a 16-bit length, a type
byte, and a payload; the length counts the type byte and the payload.

| Message         | Type | Direction       | Payload                                                       |
|-----------------|------|-----------------|---------------------------------------------------------------|
| `HELLO`         | 1    | client → server | protocol version (u8), client's UDP port (u16)                |
| `WELCOME`       | 2    | server → client | session (u32), heartbeat interval ms (u32), timeout ms (u32), sensor firmware (3 × u8) |
| `REJECT`        | 3    | server → client | reason (u8): 1 server full, 2 unsupported version             |
| `HEARTBEAT`     | 4    | both            | none                                                          |
| `SENSOR_STATUS` | 5    | server → client | event (u8): 1 silent, 2 garbled, 3 recovered; link timeout ms (u32) |
| `BYE`           | 6    | both            | none                                                          |

Each UDP datagram is 35 bytes: the magic bytes `TFNS`, the protocol version
(u8), the session (u32), a sequence number (u32), the server's time since
boot in microseconds (u64), its UTC time in microseconds (u64, 0 until set),
then distance, strength and raw chip temperature (u16 each).

The server sends datagrams only to the IP address of the client's TCP
connection, and the client accepts them only from the server's address.
The server sends a heartbeat every second and closes a session after 3 s
without a message from the client; both values travel in `WELCOME`.

## Layout

| Path                         | Contents                                                     |
|------------------------------|--------------------------------------------------------------|
| `libs/tfmini_net/`           | Protocol: messages, encoding, client table, server and client cores |
| `libs/tfmini_net_sockets/`   | The cores' actions on BSD sockets, for Linux and lwIP        |
| `firmware/main/`             | Wi-Fi, SNTP, mDNS, the network task, and the wiring of the parts |
| `client/`                    | `tfmini-client` and its display code                         |

The firmware's mDNS support comes from the `espressif/mdns` package of the
ESP-IDF component registry; `firmware/dependencies.lock` pins its version.

The cores take events and return actions, with no sockets and no clock, so
the host tests cover the whole protocol. The loopback tests in
`libs/tfmini_net_sockets/test/` run the real socket layer and both cores
together.
