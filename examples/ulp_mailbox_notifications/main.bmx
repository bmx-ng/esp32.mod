SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Import ESP32.LP.Sync
Include "shared.bmx"

If LPStart() <> 0 Then RuntimeError "LP start failed"
Local ok:Int = LPMailboxEnableNotifications()
For Local i:Int = 0 Until 5000
    If ready Then Exit
    Delay 1
Next
ok :& ready = 1
Local value:UInt
For Local i:UInt = 1 To 5
    ok :& LPMailboxSend(i)
    ok :& LPMailboxWait()
    ok :& LPMailboxReceive(value)
    ok :& value = i
Next
ok :& LPMailboxNotificationCount() >= 5
While True
    Print "LP mailbox notification pass=" + ok + ", HP interrupts=" + LPMailboxNotificationCount() + ", reply=" + value
    Delay 1000
Wend
