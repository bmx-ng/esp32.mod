# ESP32-C5, ESP32-C6 and ESP32-P4 LP Core counter

This example builds two BlitzMax programs into one ESP32-C5, ESP32-C6 or ESP32-P4 firmware image.
`main.bmx` runs on the main CPU. `counter_lp.bmx` runs as a freestanding LP
Core image, increments a shared counter, and requests a wakeup at three.
The [LP language and API reference](../../../../../bcc2/docs/esp32-lp-language.md)
lists the syntax and GPIO calls currently supported by the LP compiler.

With ESP-IDF 6.1 configured and an ESP32-C6-N16 board profile:

```sh
bmk makeapp -r -l esp32 -board esp32c6_n16 \
  -ulp-source counter_lp.bmx -o ulp_counter main.bmx
```

The LP file is selected explicitly by `-ulp-source`; `-l esp32` remains the
main target. Both programs import `ESP32.LP`. The LP uses `Delay` (in
milliseconds) and `LPWakeMainCPU`. The main program uses `LPEnableWakeup`,
`LPStart`, `LPDeepSleep` and `LPWokeMainCPU`.

Both source files declare `Global counter:Int {lp_shared}`. This gives the
programs access to the same retained value. The HP declaration has no
initializer. This is a single-writer example; complex shared state needs
an explicit synchronization protocol.

On a USB-Serial/JTAG connection, opening the serial port after deep sleep can
reset the main CPU and clear its recorded wake cause. The example also checks
the LP-owned counter in RTC memory, then prints `LP Core counter=3`.
For an uninterrupted monitor on a board with a USB-to-UART bridge, select
`CONFIG_ESP_CONSOLE_UART_DEFAULT=y` (UART0) in ESP-IDF's `sdkconfig`, rebuild,
and monitor the bridge port. On the tested ESP32-C6-N16, that showed
`rst:0x5 (SLEEP_WAKEUP)` and `LP Core woke HP CPU; counter=3`.

For the XIAO ESP32-C5, use the same two sources:

```sh
bmk makeapp -r -l esp32 -board xiao_esp32c5 \
  -ulp-source counter_lp.bmx -o ulp_counter_c5 main.bmx
```

The XIAO ESP32-C5 image built with ESP-IDF 6.1. bmk reported a static LP
footprint of 1420 bytes and stack headroom of 2660 bytes. The expected
hardware result is `SLEEP_WAKEUP` and `counter=3`. On 27 November 2026, the XIAO ESP32-C5 rev 1.0 with 8 MB flash was
flashed and verified. Its USB serial output reported
`LP Core woke HP CPU; counter=3`.

For Waveshare ESP32-P4-NANO (production revision 3.1 or newer):

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source counter_lp.bmx -o lp_p4_counter main.bmx
```

Verified on 30 November 2026 with revision 3.1, 16 MB flash and 32 MB
PSRAM. UART reported `rst:0x5 (PMU_SYS_PWR_DOWN_RESET)` and
`LP Core woke HP CPU; counter=3`. bmk reported 1424 bytes static footprint
and 2656 bytes stack headroom.
