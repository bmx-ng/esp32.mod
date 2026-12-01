# Confirmed LP mailbox delivery

The HP and LP programs exchange 32 numbered messages in two rounds. HP uses
`LPAsyncMailboxSendConfirmed` with a bounded timeout. LP arms one 16-message
receive per round, dispatches each callback in foreground BlitzMax, and
writes a shared application acknowledgement. Both endpoints deinitialize
and reinitialize their mailbox between rounds. No GPIO wiring is needed.

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source confirmed_lp.bmx -o ulp_async_mailbox_confirmed main.bmx
```

For XIAO C5 or C6, replace the board name with `xiao_esp32c5` or
`xiao_esp32c6`. The local `pre.bmk` reserves 8 KiB of LP RAM for the mailbox
driver, queue and stack.

P4, XIAO C5 and XIAO C6 hardware runs on 1 December 2026 each reported
32 accepted messages, two LP and HP initialization rounds, `LP error=0`,
and `done=1`. On C5/C6 the LP PMU software interrupt routes to ESP-IDF's
mailbox handler and is rearmed from foreground after each callback.
With the 8 KiB LP reservation, bmk reported 5,292 bytes of stack headroom
on P4 and 4,308 bytes on C5 and C6.
