# ESP32 LP UART loopback

With power disconnected, connect **GPIO5 (TX) to GPIO4 (RX)** through a
1 kΩ resistor. On the Waveshare ESP32-P4 Nano these are adjacent pins
P1-11 and P1-12. Refer to the [board schematic](https://files.waveshare.com/wiki/ESP32-P4-NANO/ESP32-P4-NANO-schematic.pdf)
and verify the GPIO labels; do not use the default P4 LP UART GPIO14/15
because those are connected to the onboard ESP32-C6 companion. The P4
LP GPIO matrix allows routing to GPIO5 and GPIO4. On C5/C6 they are the
fixed LP UART pins; ensure the selected board exposes them.

No second board or separate UART adapter is needed. Reconnect USB for the
main CPU's serial output and flashing.

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source uart_lp.bmx -o ulp_uart_loopback main.bmx
```

The HP configures the LP UART at 9600 baud, starts LP and enters deep
sleep. LP sends five binary bytes and checks their returned values, then
checks an empty timeout and a partial timeout, and sends another byte to
verify recovery. It publishes counts, flags and pass/fail, wakes HP and
stops itself.

Expected serial output after deep sleep:

```text
LP UART pass=1, written=5, received=5
empty=0, partial=1, recovered=1, errors=0
idle=1, initial=0, bytes=85,170,0,255,66
```

Verified on a P4 Nano at 9600 baud on 30 November 2026, three consecutive
runs. The expanded test also checks blocking reads of ready data, invalid
arguments and zero-length writes. P4 LP static footprint: 2872 bytes;
stack headroom: 1208 bytes. C5/C6 builds pass with 700 bytes of headroom.
Hardware testing of those chips' UART paths remains pending.
