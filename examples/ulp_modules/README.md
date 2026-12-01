# Freestanding modules on both ESP32 processors

The main CPU and LP Core both import and execute ordinary BlitzMax code from
`Embedded.Math.Filters`. This module imports `Embedded.Math.Integer`, so
the sample also exercises transitive module dependencies. Both modules mark
LP compatibility with `ModuleInfo "LPCompatible: 1"`.

- `main.bmx`: enables LP wakeup, starts the LP Core and enters deep sleep.
  Once awake, it independently runs the same filter and checks the LP result.
- `filter_lp.bmx`: computes an integer sensor filter using an imported value
  Struct and a Var parameter, publishes the result, wakes HP and stops LP.
- `shared.bmx`: declares the shared result in both programs.

Build from this directory:

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source filter_lp.bmx -o ulp_modules main.bmx
```

Use the appropriate board profile for other supported LP Core chips.
Both processor images are built in one invocation; do not build or flash
the LP source separately. No additional wiring or sensor is required.

Expected output over the main CPU's serial console:

```text
LP module test started; entering deep sleep
rst:0x5 (PMU_SYS_PWR_DOWN_RESET)
LP modules pass=1, main=800, LP=800
```

The P4 Nano test was verified on hardware. The sensor readings (1250 and
600) are deliberately synthetic so that the correct result, 800, is
repeatable. The module's functions use no normal BlitzMax runtime in the
LP image. The verified P4 build used 1688 bytes of LP static memory
and left 2392 bytes of stack headroom.
