# P4 LP I²C interrupt and recovery test

Leave the target's LP I²C pins unconnected to a device and to each other.
P4 uses GPIO5 SDA and GPIO4 SCL; C5 uses GPIO2/GPIO3; C6 uses GPIO6/GPIO7.
HP enables their internal pull-ups through `LPPrepareDefaultI2C()`.
The LP program starts two interrupt-driven address probes at unused 7-bit
addresses and checks that each completes with a NACK. It resets the controller
between probes to verify recovery.

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source i2c_lp.bmx -o ulp_i2c_interrupt main.bmx
```

The P4 hardware run on 1 December 2026 reported NACK (`events=2`) for both
addresses and two LP I²C interrupts, demonstrating recovery for a second
transaction.
The XIAO C5 and C6 hardware runs reported the same result with their fixed
GPIO2/GPIO3 and GPIO6/GPIO7 pins respectively. All three targets completed
two NACK interrupts and a recovery probe on 1 December 2026.
The default 4 KiB LP builds reported stack headroom of 1,556 bytes on P4
and 1,572 bytes on C5 and C6.

## P4-to-C6 device transfer

`device_main.bmx` and `device_lp.bmx` exercise a successful write and read
with the ESP-IDF C6 slave in `../ulp_i2c_two_c6/slave`. Connect P4 GPIO5
to C6 GPIO2 (SDA), P4 GPIO4 to C6 GPIO3 (SCL), and GND to GND. Add one
10 kΩ resistor from the P4 3V3 pin to SDA and another from P4 3V3 to SCL.
Do not connect the two boards' 3V3 pins directly. Both boards use USB power.
The C6 slave replies with `$5a` at address `$23`.

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source device_lp.bmx -o ulp_i2c_device device_main.bmx
```

On 1 December 2026, the P4 LP program reported `write=1, events=1`,
`read=1, count=1, value=90, events=1`, two interrupts and `done=1`.
