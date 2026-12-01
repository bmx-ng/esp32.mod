# ESP32 LP timer interrupts

```sh
bmk makeapp -r -l esp32 -board esp32c6_n16 \
  -ulp-source interrupt_lp.bmx -o lp_timer_interrupt main.bmx
```

The LP starts immediately, allows the HP to enter deep sleep, then arms a
500 ms timer. Its BlitzMax handler re-arms the alarm and counts interrupts.
The foreground uses LPWaitForInterrupt to wait and disables the interrupt
when finished. Expected UART output: `LP timer interrupts=3, failed=0`.

Build tested on C5, C6 and P4. On 30 November 2026, the P4 Nano
reported `rst:0x5 (PMU_SYS_PWR_DOWN_RESET)` and
`LP timer interrupts=3, failed=0`. Hardware checks on C5 and C6 remain pending.
