# ESP32-P4 LP ADC voltage divider

Use two 10 kΩ resistors to connect P4 Nano GPIO20 (ADC1 channel 4) to
approximately 1.65 V:

```text
3V3 ---- 10k ----+---- 10k ---- GND
                |
              GPIO20
```

Disconnect power before wiring. Use 3V3, not 5V.

Build from this example directory:

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source adc_lp.bmx -o ulp_adc_divider main.bmx
```

The HP program prepares ADC1 at 12 dB and enters deep sleep. The LP
program uses the portable Embedded.Hardware.ADC module to take sixteen
12-bit raw readings, checking invalid and unprepared pins. LP publishes
the average, minimum and maximum, wakes HP and stops. HP takes its own
raw and calibrated voltage readings for comparison.

The initial test reported:

```text
LP ADC pass=1, samples=16, raw=1743
min=1742, max=1746, HP raw=1731, HP mV=1645
```

Exact raw counts depend on the board, voltage and resistor tolerances.
The test checks proximity to the expected voltage and HP raw reading.
C5 and C6 do not support the dedicated LP ADC. Their LP builds reject
this example; normal HP ADC remains available on those devices.

The optional `entropy_conflict.bmx` HP test uses the same LP source but
does not start the LP program. It checks that LPPrepareADC refuses to
prepare ADC during and after runtime ADC-backed RNG entropy use.
Build with the same command, replacing main.bmx with entropy_conflict.bmx.
The main example verifies the reverse conflict too: attempting to enable
ADC-backed entropy after LP ADC preparation has no effect.

The final divider firmware passed three consecutive deep-sleep cycles
on 30 November 2026. LP mean was 1743 in every run; HP calibrated voltage
was 1640–1643 mV. The entropy conflict test also passed. LP static memory
footprint: 1956 bytes; available stack headroom: 2124 bytes.
