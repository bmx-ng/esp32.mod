# ESP-IDF asynchronous mailbox and LP UART interrupt

Connect ESP32-P4 Nano GPIO5 (LP UART TX) to GPIO4 (LP UART RX) through a
1 kΩ resistor. Build with the P4 board profile:

```sh
bmk makeapp -r -l esp32 -board waveshare_esp32_p4_nano \
  -ulp-source async_lp.bmx -o ulp_async_mailbox_irq main.bmx
```

The LP initializes ESP-IDF's mailbox before HP, arms a one-message receive,
then sets the shared `ready` flag. HP initializes its endpoint and sends 7.
The IDF callback runs in the LP ISR and queues that value; LP foreground
dispatches it to `OnMessage(value:UInt) {lp_mailbox_callback}`. LP sends a UART byte through the GPIO loopback, and its
`{lp_interrupt="uart"}` handler captures the receive event. A shared handshake
lets HP arm its async callback before LP sends the reply 8. HP dispatches its
queue to `OnReply(value:UInt)` and prints the result.

The example's `pre.bmk` reserves 8 KiB of LP RAM to leave room for the
callback queue, native driver frames and interrupts.

On the connected P4 Nano with GPIO5-to-GPIO4 loopback, the hardware test on
1 December 2026 reported `reply=8, received=1`, `LP UART interrupts=1`,
`events=1`, and zero HP queue drops. With the 8 KiB reservation the P4 build
reported 4768 bytes of stack headroom; C5 and C6 each reported 4172 bytes.
The default 4 KiB C5/C6 builds left only 84 bytes, motivating the larger
reservation. The C5/C6 binaries are
compile and link checked; their async mailbox path is not yet hardware tested.

`LPAsyncMailboxStart(count)` arms a finite IDF callback receive. The callback
stores values in a fixed 16-word queue; `LPAsyncMailboxRead` and
`LPAsyncMailboxDispatch` are foreground operations. If the queue fills,
`LPAsyncMailboxDropped` increments. IDF does
not allow a send from one endpoint while its own async receive remains active.
Do not enable the older `LPMailboxEnableNotifications` doorbell in this image:
both modes own the same P4 mailbox interrupts.
