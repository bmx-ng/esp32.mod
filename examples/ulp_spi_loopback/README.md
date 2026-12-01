# ESP32-P4 LP SPI loopback

With power disconnected, remove any previous test wiring and connect
GPIO5 (MOSI) to GPIO4 (MISO) through a 1 kΩ resistor. GPIO2 is the SPI
clock and GPIO3 is the software-controlled CS; leave both unconnected.
The P4 Nano routes the SPI signals through the LP GPIO matrix, avoiding
the pins shared with onboard peripherals.

Build from this directory:

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source spi_lp.bmx -o ulp_spi_loopback main.bmx
```

The HP program prepares the LP SPI master and enters deep sleep. LP
checks transfers of 1, 3, 5, 59, 60, 61 and 123 bytes using deliberately
misaligned buffers, verifies sentinels before and after them, and tests
write-only, repeat-byte read, in-place transfer and invalid arguments.
It controls CS using GPIO, then wakes HP and stops.

Expected serial output (mode 0, MSB-first, nominal 100 kHz):

```text
LP SPI pass=1, tests=7, bytes=312
failed length=0, baud=100000
captured=85,170,0,255,66
```

The TestBaud, TestMode and TestBitOrder constants in shared.bmx allow
alternative HP preparation configurations (10 kHz to 1 MHz, modes 0–3,
0 for LSB-first or 1 for MSB-first). Physical clock phase, bit order and
frequency are not independently measured by an internal data loopback.
The example is not an SPI-device interoperability test.

Verified on the P4 Nano during HP deep sleep with mode 0 at 100 kHz
MSB-first, mode 1 at 250 kHz LSB-first, mode 2 at 500 kHz MSB-first
and mode 3 at a requested 1 MHz LSB-first (nominal 972222 Hz). All
seven lengths and additional checks passed in each setting. The P4
LP image uses 3120 bytes of static memory, leaving 960 bytes for stack.
C5 and C6 LP SPI imports are rejected by bmk.
