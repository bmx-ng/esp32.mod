# P4 hardware mailbox notifications

Build with `-l esp32 -board waveshare_esp32_p4_nano -ulp-source notify_lp.bmx main.bmx`.
The shared one-slot mailbox still holds each value. Call `LPMailboxEnableNotifications()` on both processors after `LPStart()`. `LPMailboxWait()` blocks until a value is available. Five immediate round trips verify that hardware interrupts arrive in both directions. The polled `LPMailboxSend()` and `LPMailboxReceive()` calls remain valid and retain their full/empty behavior. There is one foreground participant per processor; these functions are not ISR-safe. The doorbell uses hardware entries 0 and 8 and cannot coexist with ESP-IDF's `lp_core_mailbox` driver. P4 is currently the only tested hardware notification target.
