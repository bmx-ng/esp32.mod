# ESP32 LP foreground synchronization

No wiring is required. Import ESP32.LP.Sync on each processor.

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source sync_lp.bmx -o ulp_sync main.bmx
```

The HP holds the shared lock while LP attempts a timed acquisition.
After the reply, both increment a shared counter and mirror under the
lock. The test also exercises the bidirectional polled single-slot
mailbox. Expected result: LP sync pass=1, counter=2000, mirror=2000, reply=101.

Use one foreground participant per core only. No nesting or ISR use.
The mailbox is software-polled, not a hardware interrupt or wake source.

The P4 Nano passed three consecutive hardware runs, with counter and mirror
both 2000 and mailbox reply 101. Static footprint: 1840 bytes; stack
headroom: 2240 bytes.
