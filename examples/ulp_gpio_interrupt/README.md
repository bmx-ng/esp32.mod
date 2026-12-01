# ESP32 LP GPIO interrupts

With power disconnected, connect GPIO0 and GPIO1 through a 1 kΩ resistor.
On the XIAO C5 these are D1 and D0. Check the board pinout before using
other boards. Both pins must be available and free from onboard circuitry.

```sh
bmk makeapp -r -l esp32 -board esp32c6_n16 \
  -ulp-source gpio_lp.bmx -o lp_gpio_interrupt main.bmx
```

The LP drives three rising edges on GPIO0, and a handler counts rising
edges on GPIO1. It disables interrupts and makes GPIO0 an input again
before waking HP. Expected UART output:
`LP GPIO interrupts=3, failed=0`.

The two-pin example builds on C5, C6 and P4. Hardware testing of the
two-pin version is pending.

## P4 Nano self-triggered test

The P4 Nano has GPIO5 available on its header. With GPIO5 unconnected, use
its input and output simultaneously to generate and receive the edges on
one pin. No jumper is required.

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source p4_gpio_lp.bmx -o lp_gpio_interrupt p4_main.bmx
```

On 30 November 2026 the P4 Nano reported
`rst:0x5 (PMU_SYS_PWR_DOWN_RESET)` and
`LP GPIO interrupts=3, failed=0`. Stack headroom was 2012 bytes.
