# ESP32 LP shared structs and static arrays

Build with ESP-IDF 6.1 and a supported LP board profile:

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source records_lp.bmx -o lp_aggregates main.bmx
```

The main CPU starts the LP and enters deep sleep. The LP fills a nested
record with mixed Byte, Short, Int and UInt fields, arrays within that
record, a top-level array of records, and top-level Short and Byte arrays.
It then wakes HP and stops. HP validates every field and element.
The original hardware test also used a different declaration order on HP.

Both programs Include the same `shared.bmx` file, containing ordinary
BlitzMax declarations with `{lp_shared}`. The LP owns storage and initialization. The main program
uses the same names and types, with no initializer.

On 30 November 2026, the P4 Nano UART reported:

```
rst:0x5 (PMU_SYS_PWR_DOWN_RESET)
LP shared aggregates pass=1
sequence=123456, value=-1234, channel=60000
```

The same Include-based source builds on C5 and C6. The P4 hardware
run has 2184 bytes of stack headroom; C5 and C6 builds have 1548 bytes.

Changing the LP record field order and the Byte array length caused the
incompatible builds to fail. bmk reported the shared variable whose
layout differs, and a missing declaration also produced a named diagnostic.
