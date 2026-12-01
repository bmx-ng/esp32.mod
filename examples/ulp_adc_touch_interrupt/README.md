# P4 LP ADC and touch interrupts

The P4 Nano test uses GPIO20 for ADC1 and GPIO2 for touch channel 1. An ADC
conversion completes even when GPIO20 is unconnected; its raw value is then
undefined as a sensor measurement. Attach a loose jumper wire to GPIO2 as a
simple touch electrode; leave its other end free.

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source sensors_lp.bmx -o ulp_adc_touch_interrupt main.bmx
```

HP prepares both peripherals before starting LP. LP arms an interrupt-driven
ADC1 conversion and touch scan-done interrupt, then reads the conversion and
touch filter values. The touch handler records the range across 100 scans.
On 1 December 2026, P4 reported an ADC completion interrupt and 100 touch
reads ranging from 5,581 to 5,584 with the GPIO2 jumper attached. The
longer baseline run reported 6,273 reads ranging from 5,641 to 5,650, and
`LPStopTouch()` returned success. These are untouched baselines; a
30-second contact-and-release run recorded 18,681 scans, minimum 5,609 and
maximum 6,114, before returning near 5,617. The finger-contact change is
much larger than the untouched drift. The example sets a 20-unit relative
active threshold for this loose jumper electrode and records active and
inactive interrupt counts. With this threshold, a second contact run
reported 5 active and 4 inactive events, 18,020 reads and a 6,555 maximum.
An untouched 30-second run at a 100-unit threshold reported zero active and
inactive events. Choose the threshold for the electrode and environment;
the default is 100 raw units. The final P4 LP build reported 1,016 bytes
of stack headroom in the default 4 KiB reservation.
