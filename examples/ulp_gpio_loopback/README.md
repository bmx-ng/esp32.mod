# ESP32 LP GPIO bidirectional loopback

On XIAO ESP32-C5, with power disconnected, connect D0 (GPIO1) to D1
(GPIO0) through a 1 kΩ resistor. On ESP32-C6 use GPIO0 and GPIO1.
Power the board and build:

```sh
bmk makeapp -r -l esp32 -board xiao_esp32c5 \
  -ulp-source loopback_lp.bmx -o gpio_loopback main.bmx
```

Flash using the ESP-IDF flash arguments. The LP program drives low, high,
and low in each direction and switches the output back to input before
changing direction. The result mask is 1 for GPIO0 to GPIO1, 2 for GPIO1
to GPIO0, and 3 if both pass. The main CPU enters deep sleep and reports
the retained result after wake.

On 27 November 2026, the XIAO ESP32-C5 reported
`LP GPIO loopback mask=3`. Its boot log also reported an 8 MB PSRAM pool
and a successful SPI SRAM memory test. The LP static footprint was 1932
bytes, leaving 2148 bytes of stack headroom.
