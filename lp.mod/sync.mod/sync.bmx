SuperStrict
Module ESP32.LP.Sync

?esp32
Extern "C"
    ' One foreground participant per processor. Do not call from interrupts.
    Function LPLock:Int(timeoutMilliseconds:UInt = 100) = "bmx_esp32_lp_lock"
    Function LPUnlock:Int() = "bmx_esp32_lp_unlock"
    Function LPMailboxSend:Int(value:UInt) = "bmx_esp32_lp_mailbox_send"
    Function LPMailboxReceive:Int(value:UInt Var) = "bmx_esp32_lp_mailbox_receive"
    ' P4 hardware doorbells are opt-in. Call on both processors after LPStart.
    Function LPMailboxEnableNotifications:Int() = "bmx_esp32_lp_mailbox_enable_notifications"
    Function LPMailboxNotificationCount:UInt() = "bmx_esp32_lp_mailbox_notification_count"
    Function LPMailboxWait:Int() = "bmx_esp32_lp_mailbox_wait"
    ' ESP-IDF asynchronous mailbox. Initialize on LP before HP. Its receive
    ' callback runs in an ISR and stores messages in a 16-word foreground queue.
    ' Do not combine this mode with LPMailboxEnableNotifications.
    Function LPAsyncMailboxInit:Int() = "bmx_esp32_lp_async_mailbox_init"
    Function LPAsyncMailboxSend:Int(value:UInt) = "bmx_esp32_lp_async_mailbox_send"
    ' Wait until the peer accepts this value, with a bounded timeout.
    Function LPAsyncMailboxSendConfirmed:Int(value:UInt, timeoutMilliseconds:UInt = 100) = "bmx_esp32_lp_async_mailbox_send_confirmed"
    Function LPAsyncMailboxDeinit:Int() = "bmx_esp32_lp_async_mailbox_deinit"
    Function LPAsyncMailboxStart:Int(count:UInt) = "bmx_esp32_lp_async_mailbox_start"
    Function LPAsyncMailboxCancel:Int(remaining:UInt Var) = "bmx_esp32_lp_async_mailbox_cancel"
    Function LPAsyncMailboxRead:Int(value:UInt Var) = "bmx_esp32_lp_async_mailbox_read"
    Function LPAsyncMailboxDropped:UInt() = "bmx_esp32_lp_async_mailbox_dropped"
    Function LPMemoryBarrier() = "bmx_esp32_lp_memory_barrier"
End Extern
?

?esp32ulp
Extern "C"
    ' Dispatch queued messages to the single {lp_mailbox_callback} Function.
    Function LPAsyncMailboxDispatch:Int() = "bmx_esp32_lp_async_mailbox_dispatch"
End Extern
?

?esp32 And Not esp32ulp
Rem
bbdoc: Calls a BlitzMax callback for each queued async mailbox message.
about: Call from foreground code. The ESP-IDF ISR only stores messages in a fixed queue.
End Rem
Function LPAsyncMailboxDispatch:Int(callback(value:UInt))
    Local value:UInt
    Local count:Int
    While LPAsyncMailboxRead(value)
        callback(value)
        count :+ 1
    Wend
    Return count
End Function
?
