SuperStrict
Import ESP32.LP
Import ESP32.LP.Sync
Include "shared.bmx"

If Not LPMailboxEnableNotifications() Then LPStop()
ready = 1
Local value:UInt
For Local i:UInt = 1 To 5
    If Not LPMailboxWait() Then LPStop()
    If Not LPMailboxReceive(value) Or value <> i Then LPStop()
    If Not LPMailboxSend(LPMailboxNotificationCount()) Then LPStop()
Next
LPStop()
