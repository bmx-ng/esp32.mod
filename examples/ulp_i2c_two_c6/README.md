# ESP32-C6 LP Core I²C, two-board test

The N16 board runs `master.bmx` on its main CPU and `master_lp.bmx` on its LP
Core. A second C6 runs the ESP-IDF I²C slave in `slave/`. The LP program uses
the portable `Embedded.Hardware.I2C` API to read `0x5A`, write `0xA5`, then
write `0x10` and read `0x5A` in one repeated-start transfer. It also probes
unused address `0x24` to check that a NACK returns. It wakes the main CPU and
shares the transfer results and bytes through fixed-width globals.

Wire the N16's GPIO6 (SDA) to the second board's GPIO2 (SDA), GPIO7 (SCL) to
GPIO3 (SCL), and GND to GND. Add one pull-up resistor from SDA to 3V3 and
another from SCL to 3V3. The tested setup used 10 kΩ resistors and short
wires at 100 kHz. Power both boards by USB; do not join their 3V3 pins. The
second board's firmware uses address `0x23` and queues `0x5A` bytes.

Build and flash the slave with ESP-IDF 6.1. Select an 8 MB C6 board for this
example; adjust `slave/sdkconfig.defaults` if yours has another flash size.

```sh
cd slave
idf.py set-target esp32c6
idf.py build
idf.py -p SLAVE_PORT flash
```

Build the N16 image with bmk, selecting the separate LP source explicitly:

```sh
bmk makeapp -r -l esp32 -board esp32c6_n16 \
  -ulp-source master_lp.bmx -o ulp_i2c_master master.bmx
```

For a UART bridge that stays connected through deep sleep, set
`CONFIG_ESP_CONSOLE_UART_DEFAULT=y` and disable
`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG` in the generated ESP-IDF `sdkconfig`, then
rebuild and flash the N16 image using the flash command printed by the build.
The normal USB-Serial/JTAG connection may
disconnect during deep sleep. The LP source delays one second before reading
so the main CPU has entered sleep before the LP Core signals wake.

ESP-IDF's C6 LP I²C multi-device test disables slave clock stretching, and
the slave here applies the same setting. The tested run on 25 November 2026
showed `rst:0x5 (SLEEP_WAKEUP)` followed by
`LP I2C read=1, first=90, write=1, combined=1, combinedByte=90, missing=-1`.
The `missing=-1` result means the unused address NACKed and the LP code
continued to wake the main CPU.
The slave separately logged `0xA5` and `0x10` as received bytes. The LP ELF
had no undefined symbols or normal BlitzMax runtime symbols. Its `_bss_end`
was `0x50000d30`, leaving 704 bytes between static
data and the reserved stack top. Recompiling the LP units with GCC's
`-fstack-usage` reported 32 bytes for the BlitzMax entry, 48 for the
combined-transfer wrapper, and 96 for ESP-IDF's combined-transfer routine.
That 176-byte ordinary call path excludes interrupt and startup stack use;
it is not a measured maximum stack use.

## LP GPIO loopback

With the boards unplugged, connect GPIO0 to GPIO1 on the N16 through a
1 kΩ resistor. Keep the I²C wiring on GPIO6/GPIO7. After powering both boards,
reset the slave first to refill its reply buffer, then reset the N16.
The LP Core drives GPIO0 low, high, then low, sampling GPIO1 after each
change. It returns GPIO0 to input mode before waking the main CPU.
The UART should report `LP GPIO loopback pass=1`.

The N16 hardware run reported `SLEEP_WAKEUP` and
`LP GPIO loopback pass=1`.

## I²C timeout and recovery

A separate diagnostic kept the LP Core retrying a one-byte read at address
`0x23` while the main CPU logged the results over UART. With a temporary
1 kΩ resistor from SCL to ground and the existing 10 kΩ pull-up in place,
attempts 1–10 returned `I2CErrorTimeout` (`-2`). After the resistor was
disconnected, attempt 11 returned one byte, `0x5A`. Subsequent reads also
succeeded in the same LP session without reinitializing I²C.
