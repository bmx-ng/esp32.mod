# Periodic ESP32 LP wake

Build with ESP-IDF 6.1 and any supported LP board profile:

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source periodic_lp.bmx -o lp_periodic main.bmx
```

The LP starts once per second, increments its retained shared count, and
calls LPSleep to power down between invocations. At three it requests HP
wake and calls LPStop to stop further scheduled wakes. Expected UART
output: `LP periodic wake: count=3`.

Build tested on C5, C6 and P4. On 30 November 2026, the P4 Nano
reported `rst:0x5 (PMU_SYS_PWR_DOWN_RESET)` and
`LP periodic wake: count=3`. Hardware checks on C5 and C6 remain pending.
